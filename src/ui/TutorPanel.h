#pragma once

#include <QLineEdit>
#include <QPushButton>
#include <QString>
#include <QTextBrowser>
#include <QVector>
#include <QWidget>

class TutorPanel final : public QWidget {
    Q_OBJECT

public:
    explicit TutorPanel(QWidget* parent = nullptr);

    void resetTranscript(const QString& greeting);
    void appendUser(const QString& text);
    void appendAssistant(const QString& text);
    void beginAssistantStream();
    void updateAssistantStream(const QString& text);
    void finishAssistantStream(const QString& text);
    void setBusy(bool busy);
    void setHintLevel(int level);

signals:
    void messageSubmitted(const QString& message);
    void hintRequested();

private:
    struct TranscriptEntry {
        QString speaker;
        QString text;
        QString cssClass;
    };

    void appendEntry(const QString& speaker, const QString& text, const QString& cssClass);
    void renderTranscript();

    QTextBrowser* transcript_ = nullptr;
    QLineEdit* input_ = nullptr;
    QPushButton* sendButton_ = nullptr;
    QPushButton* hintButton_ = nullptr;
    QVector<TranscriptEntry> transcriptEntries_;
    int streamingEntryIndex_ = -1;
};
