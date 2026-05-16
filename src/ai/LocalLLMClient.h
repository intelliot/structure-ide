#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <QStringList>
#include <functional>

struct LLMSettings {
    QString endpointUrl = "http://127.0.0.1:11434/v1/chat/completions";
    QString modelName = "gemma4:e2b";
    double temperature = 0.2;
    int maxTokens = 512;
    int timeoutMs = 10000;
    QString keepAlive = "1h";
    bool warmupOnStart = true;
};

struct ChatMessage {
    QString role;
    QString content;
};

struct ChatResponse {
    bool ok = false;
    bool truncated = false;
    QString content;
    QString error;
    QString finishReason;
};

class LocalLLMClient : public QObject {
    Q_OBJECT

public:
    explicit LocalLLMClient(QObject* parent = nullptr);

    void setSettings(const LLMSettings& settings);
    LLMSettings settings() const;

    void warmup();
    ChatResponse sendChat(const QString& systemPrompt, const QVector<ChatMessage>& messages);
    void sendChatStream(const QString& systemPrompt,
                        const QVector<ChatMessage>& messages,
                        const std::function<void(const QString&)>& onPartial,
                        const std::function<void(const ChatResponse&)>& onFinished);

private:
    QNetworkAccessManager network_;
    LLMSettings settings_;
};
