#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <QStringList>

struct LLMSettings {
    QString endpointUrl = "http://127.0.0.1:11434/v1/chat/completions";
    QString modelName = "gemma4:e4b";
    double temperature = 1.0;
    int maxTokens = 700;
    int timeoutMs = 120000;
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
