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

namespace {
QUrl ollamaGenerateUrl(const QString& endpointUrl)
{
    QUrl url(endpointUrl);
    if (!url.isValid()) {
        return {};
    }

    if (url.port() == 11434) {
        url.setPath("/api/generate");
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

    const QUrl nativeOllamaUrl = ollamaGenerateUrl(settings_.endpointUrl);
    if (nativeOllamaUrl.isValid()) {
        postAndForget(network_, nativeOllamaUrl, QJsonObject{
            {"model", settings_.modelName},
            {"prompt", "Reply with: ready"},
            {"stream", false},
            {"keep_alive", settings_.keepAlive.isEmpty() ? QStringLiteral("1h") : settings_.keepAlive},
            {"options", QJsonObject{
                {"temperature", 0},
                {"num_predict", 4},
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

    QJsonArray jsonMessages;
    jsonMessages.append(QJsonObject{{"role", "system"}, {"content", systemPrompt}});
    for (const ChatMessage& message : messages) {
        jsonMessages.append(QJsonObject{{"role", message.role}, {"content", message.content}});
    }

    QJsonObject payload{
        {"model", settings_.modelName},
        {"temperature", settings_.temperature},
        {"max_tokens", settings_.maxTokens},
        {"messages", jsonMessages},
    };

    QNetworkRequest request(QUrl(settings_.endpointUrl));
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
            + " seconds. The model may still be loading; try again or increase the local LLM timeout in Settings.";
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
    const QJsonArray choices = document.object().value("choices").toArray();
    if (choices.isEmpty()) {
        response.error = "Local LLM response did not include choices.";
        return response;
    }

    response.content = choices.first().toObject().value("message").toObject().value("content").toString().trimmed();
    response.ok = !response.content.isEmpty();
    if (!response.ok) {
        response.error = "Local LLM response was empty.";
    }
    return response;
}
