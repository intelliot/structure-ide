#pragma once

#include <QLineEdit>
#include <QPushButton>
#include <QTextBrowser>
#include <QWidget>

class TutorPanel final : public QWidget {
    Q_OBJECT

public:
    explicit TutorPanel(QWidget* parent = nullptr);

    void resetTranscript(const QString& greeting);
    void appendUser(const QString& text);
    void appendAssistant(const QString& text);
    void setHintLevel(int level);

signals:
    void messageSubmitted(const QString& message);
    void hintRequested();

private:
    QTextBrowser* transcript_ = nullptr;
    QLineEdit* input_ = nullptr;
    QPushButton* hintButton_ = nullptr;
};
