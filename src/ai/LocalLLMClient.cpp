#include "ai/LocalLLMClient.h"

#include <QEventLoop>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrl>
#include <algorithm>
#include <memory>

namespace {
struct StreamState {
    QByteArray buffer;
    QString content;
    QString finishReason;
    bool timedOut = false;
    bool truncated = false;
};

QUrl ollamaNativeUrl(const QString& endpointUrl, const QString& path)
{
    QUrl url(endpointUrl);
    if (!url.isValid()) {
        return {};
    }

    if (url.port() == 11434) {
        url.setPath(path);
        url.setQuery({});
        return url;
    }

    return {};
}

void postAndForget(QNetworkAccessManager& network, const QUrl& url, const QJsonObject& payload)
{
    if (!url.isValid()) {
        return;
    }

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    QNetworkReply* reply = network.post(request, QJsonDocument(payload).toJson(QJsonDocument::Compact));
    QObject::connect(reply, &QNetworkReply::finished, reply, &QNetworkReply::deleteLater);
}

QJsonArray jsonMessagesFor(const QString& systemPrompt, const QVector<ChatMessage>& messages)
{
    QJsonArray jsonMessages;
    jsonMessages.append(QJsonObject{{"role", "system"}, {"content", systemPrompt}});
    for (const ChatMessage& message : messages) {
        jsonMessages.append(QJsonObject{{"role", message.role}, {"content", message.content}});
    }
    return jsonMessages;
}

QJsonObject payloadFor(const LLMSettings& settings, const QJsonArray& messages, bool stream, bool nativeOllama)
{
    if (nativeOllama) {
        return QJsonObject{
            {"model", settings.modelName},
            {"messages", messages},
            {"stream", stream},
            {"think", false},
            {"keep_alive", settings.keepAlive.isEmpty() ? QStringLiteral("1h") : settings.keepAlive},
            {"options", QJsonObject{
                {"temperature", settings.temperature},
                {"num_predict", settings.maxTokens},
                {"num_ctx", 4096},
            }},
        };
    }

    QJsonObject payload{
        {"model", settings.modelName},
        {"temperature", settings.temperature},
        {"max_tokens", settings.maxTokens},
        {"messages", messages},
    };
    if (stream) {
        payload.insert("stream", true);
    }
    return payload;
}

QString openAIChunkFromJson(const QJsonObject& root)
{
    const QJsonArray choices = root.value("choices").toArray();
    if (choices.isEmpty()) {
        return {};
    }

    const QJsonObject choice = choices.first().toObject();
    QString chunk = choice.value("delta").toObject().value("content").toString();
    if (chunk.isEmpty()) {
        chunk = choice.value("message").toObject().value("content").toString();
    }
    return chunk;
}

bool isLengthFinishReason(const QString& reason)
{
    const QString normalized = reason.trimmed().toLower();
    return normalized == "length" || normalized == "num_predict" || normalized == "max_tokens";
}

void captureFinishReason(const QJsonObject& root, bool nativeOllama, const std::shared_ptr<StreamState>& state)
{
    QString reason;
    if (nativeOllama) {
        reason = root.value("done_reason").toString();
    } else {
        const QJsonArray choices = root.value("choices").toArray();
        if (!choices.isEmpty()) {
            reason = choices.first().toObject().value("finish_reason").toString();
        }
    }

    if (reason.isEmpty()) {
        return;
    }

    state->finishReason = reason;
    if (isLengthFinishReason(reason)) {
        state->truncated = true;
    }
}

QString streamChunkFromLine(const QByteArray& rawLine, bool nativeOllama, const std::shared_ptr<StreamState>& state)
{
    QByteArray line = rawLine.trimmed();
    if (line.isEmpty()) {
        return {};
    }

    if (!nativeOllama) {
        if (!line.startsWith("data:")) {
            return {};
        }
        line = line.mid(5).trimmed();
        if (line == "[DONE]") {
            return {};
        }
    }

    const QJsonDocument document = QJsonDocument::fromJson(line);
    const QJsonObject root = document.object();
    captureFinishReason(root, nativeOllama, state);
    if (nativeOllama) {
        return root.value("message").toObject().value("content").toString();
    }
    return openAIChunkFromJson(root);
}

void processStreamBuffer(const std::shared_ptr<StreamState>& state,
                         bool nativeOllama,
                         const std::function<void(const QString&)>& onPartial,
                         bool flushRemainder = false)
{
    int newline = -1;
    while ((newline = state->buffer.indexOf('\n')) >= 0) {
        const QByteArray line = state->buffer.left(newline);
        state->buffer.remove(0, newline + 1);
        const QString chunk = streamChunkFromLine(line, nativeOllama, state);
        if (!chunk.isEmpty()) {
            state->content += chunk;
            if (onPartial) {
                onPartial(state->content);
            }
        }
    }

    if (flushRemainder && !state->buffer.trimmed().isEmpty()) {
        const QString chunk = streamChunkFromLine(state->buffer, nativeOllama, state);
        state->buffer.clear();
        if (!chunk.isEmpty()) {
            state->content += chunk;
            if (onPartial) {
                onPartial(state->content);
            }
        }
    }
}
}

LocalLLMClient::LocalLLMClient(QObject* parent)
    : QObject(parent)
{
}

void LocalLLMClient::setSettings(const LLMSettings& settings)
{
    settings_ = settings;
}

LLMSettings LocalLLMClient::settings() const
{
    return settings_;
}

void LocalLLMClient::warmup()
{
    if (!settings_.warmupOnStart || settings_.endpointUrl.trimmed().isEmpty() || settings_.modelName.trimmed().isEmpty()) {
        return;
    }

    const QUrl nativeOllamaUrl = ollamaNativeUrl(settings_.endpointUrl, "/api/chat");
    if (nativeOllamaUrl.isValid()) {
        postAndForget(network_, nativeOllamaUrl, QJsonObject{
            {"model", settings_.modelName},
            {"messages", QJsonArray{
                QJsonObject{{"role", "system"}, {"content", "Final answer only."}},
                QJsonObject{{"role", "user"}, {"content", "Reply with: ready"}},
            }},
            {"stream", false},
            {"think", false},
            {"keep_alive", settings_.keepAlive.isEmpty() ? QStringLiteral("1h") : settings_.keepAlive},
            {"options", QJsonObject{
                {"temperature", 0},
                {"num_predict", 4},
                {"num_ctx", 4096},
            }},
        });
        return;
    }

    QJsonArray messages;
    messages.append(QJsonObject{{"role", "system"}, {"content", "You are a local warmup request."}});
    messages.append(QJsonObject{{"role", "user"}, {"content", "Reply with: ready"}});
    postAndForget(network_, QUrl(settings_.endpointUrl), QJsonObject{
        {"model", settings_.modelName},
        {"temperature", 0},
        {"max_tokens", 4},
        {"messages", messages},
    });
}

ChatResponse LocalLLMClient::sendChat(const QString& systemPrompt, const QVector<ChatMessage>& messages)
{
    ChatResponse response;
    if (settings_.endpointUrl.trimmed().isEmpty()) {
        response.error = "No local LLM endpoint configured.";
        return response;
    }

    QUrl requestUrl = QUrl(settings_.endpointUrl);
    const bool useNativeOllama = ollamaNativeUrl(settings_.endpointUrl, "/api/chat").isValid();
    QJsonObject payload;
    if (useNativeOllama) {
        requestUrl = ollamaNativeUrl(settings_.endpointUrl, "/api/chat");
    }
    payload = payloadFor(settings_, jsonMessagesFor(systemPrompt, messages), false, useNativeOllama);

    QNetworkRequest request(requestUrl);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QNetworkReply* reply = network_.post(request, QJsonDocument(payload).toJson(QJsonDocument::Compact));

    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QObject::connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
    const int timeoutMs = std::max(settings_.timeoutMs, 1000);
    timer.start(timeoutMs);
    loop.exec();

    if (timer.isActive()) {
        timer.stop();
    } else {
        reply->abort();
        reply->deleteLater();
        response.error = "Local LLM request timed out after " + QString::number(timeoutMs / 1000)
            + " seconds. Use a smaller local model or shorter response budget in Settings.";
        return response;
    }

    const QByteArray body = reply->readAll();
    if (reply->error() != QNetworkReply::NoError) {
        response.error = reply->errorString() + ": " + QString::fromUtf8(body.left(300));
        reply->deleteLater();
        return response;
    }
    reply->deleteLater();

    const QJsonDocument document = QJsonDocument::fromJson(body);
    const QJsonObject root = document.object();
    if (useNativeOllama) {
        response.content = root.value("message").toObject().value("content").toString().trimmed();
        response.finishReason = root.value("done_reason").toString();
    } else {
        const QJsonArray choices = root.value("choices").toArray();
        if (choices.isEmpty()) {
            response.error = "Local LLM response did not include choices.";
            return response;
        }
        const QJsonObject choice = choices.first().toObject();
        response.content = choice.value("message").toObject().value("content").toString().trimmed();
        response.finishReason = choice.value("finish_reason").toString();
    }

    response.truncated = isLengthFinishReason(response.finishReason);
    response.ok = !response.content.isEmpty();
    if (!response.ok) {
        response.error = "Local LLM response was empty.";
    }
    return response;
}

void LocalLLMClient::sendChatStream(const QString& systemPrompt,
                                    const QVector<ChatMessage>& messages,
                                    const std::function<void(const QString&)>& onPartial,
                                    const std::function<void(const ChatResponse&)>& onFinished)
{
    if (settings_.endpointUrl.trimmed().isEmpty()) {
        ChatResponse response;
        response.error = "No local LLM endpoint configured.";
        if (onFinished) {
            onFinished(response);
        }
        return;
    }

    QUrl requestUrl = QUrl(settings_.endpointUrl);
    const bool useNativeOllama = ollamaNativeUrl(settings_.endpointUrl, "/api/chat").isValid();
    if (useNativeOllama) {
        requestUrl = ollamaNativeUrl(settings_.endpointUrl, "/api/chat");
    }

    QNetworkRequest request(requestUrl);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    const QJsonObject payload = payloadFor(settings_, jsonMessagesFor(systemPrompt, messages), true, useNativeOllama);
    QNetworkReply* reply = network_.post(request, QJsonDocument(payload).toJson(QJsonDocument::Compact));
    auto state = std::make_shared<StreamState>();

    auto* timer = new QTimer(reply);
    timer->setSingleShot(true);
    const int timeoutMs = std::max(settings_.timeoutMs, 1000);

    QObject::connect(reply, &QNetworkReply::readyRead, this, [reply, state, useNativeOllama, onPartial] {
        state->buffer += reply->readAll();
        processStreamBuffer(state, useNativeOllama, onPartial);
    });

    QObject::connect(timer, &QTimer::timeout, reply, [reply, state] {
        state->timedOut = true;
        reply->abort();
    });

    QObject::connect(reply, &QNetworkReply::finished, this, [reply, timer, state, useNativeOllama, onPartial, onFinished, timeoutMs] {
        if (timer->isActive()) {
            timer->stop();
        }

        state->buffer += reply->readAll();
        processStreamBuffer(state, useNativeOllama, onPartial, true);

        ChatResponse response;
        response.content = state->content.trimmed();
        response.finishReason = state->finishReason;
        response.truncated = state->truncated;
        response.ok = !response.content.isEmpty();

        if (state->timedOut) {
            response.ok = false;
            response.error = "Local LLM request timed out after " + QString::number(timeoutMs / 1000)
                + " seconds. Use a smaller local model or shorter response budget in Settings.";
        } else if (reply->error() != QNetworkReply::NoError) {
            response.ok = false;
            response.error = reply->errorString();
        } else if (!response.ok) {
            response.error = "Local LLM response was empty.";
        }

        reply->deleteLater();
        if (onFinished) {
            onFinished(response);
        }
    });

    timer->start(timeoutMs);
}
