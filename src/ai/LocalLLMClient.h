#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <QStringList>

struct LLMSettings {
    QString endpointUrl = "http://localhost:8080/v1/chat/completions";
    QString modelName = "gemma-4";
    double temperature = 0.3;
    int maxTokens = 700;
    int timeoutMs = 20000;
};

struct ChatMessage {
    QString role;
    QString content;
};

struct ChatResponse {
    bool ok = false;
    QString content;
    QString error;
};

class LocalLLMClient : public QObject {
    Q_OBJECT

public:
    explicit LocalLLMClient(QObject* parent = nullptr);

    void setSettings(const LLMSettings& settings);
    LLMSettings settings() const;

    ChatResponse sendChat(const QString& systemPrompt, const QVector<ChatMessage>& messages);

private:
    QNetworkAccessManager network_;
    LLMSettings settings_;
};
