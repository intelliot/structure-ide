#include "ui/TutorPanel.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollBar>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QVBoxLayout>

namespace {
QString markdownHtml(const QString& text)
{
    return QTextDocumentFragment::fromMarkdown(text).toHtml();
}

QString messageHtml(const QString& speaker, const QString& text, const QString& cssClass)
{
    QString html;
    html += "<div class='" + cssClass + "'>";
    html += "<div class='speaker'>" + speaker.toHtmlEscaped() + "</div>";
    html += "<div class='message-text'>" + markdownHtml(text) + "</div>";
    html += "</div>";
    return html;
}
}

TutorPanel::TutorPanel(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);

    auto* title = new QLabel("AI Tutor");
    title->setObjectName("PanelTitle");
    layout->addWidget(title);

    transcript_ = new QTextBrowser(this);
    transcript_->setOpenExternalLinks(false);
    transcript_->setFrameShape(QFrame::NoFrame);
    transcript_->setStyleSheet("QTextBrowser { background: #0f141a; border: 1px solid #2a3039; border-radius: 8px; padding: 12px; }");
    transcript_->document()->setDefaultStyleSheet(R"CSS(
        body { color: #e8ecf1; font-family: -apple-system, BlinkMacSystemFont, sans-serif; font-size: 13px; }
        .assistant, .user { border: 1px solid #29313b; border-radius: 7px; margin: 0 0 10px 0; padding: 10px; }
        .assistant { background: #121a22; }
        .user { background: #14251e; border-color: #24563b; }
        .speaker { color: #51e192; font-weight: 800; margin-bottom: 4px; }
        .message-text { line-height: 1.38; }
        .message-text p { margin: 0 0 8px 0; }
        .message-text ul, .message-text ol { margin-top: 4px; margin-bottom: 8px; padding-left: 18px; }
        .message-text li { margin-bottom: 3px; }
        .message-text code { color: #ffd479; font-family: 'SF Mono', Menlo, monospace; background: #0a0f14; }
        .message-text pre { background: #0a0f14; border: 1px solid #2a3039; border-radius: 6px; padding: 8px; }
    )CSS");
    layout->addWidget(transcript_, 1);

    auto* row = new QHBoxLayout();
    input_ = new QLineEdit(this);
    input_->setPlaceholderText("Ask feedback...");
    auto* send = new QPushButton("Send", this);
    hintButton_ = new QPushButton("Hint 0", this);
    hintButton_->setObjectName("HintAction");
    send->setObjectName("CompactAction");
    row->addWidget(input_, 1);
    row->addWidget(hintButton_);
    row->addWidget(send);
    layout->addLayout(row);

    connect(send, &QPushButton::clicked, this, [this] {
        const QString text = input_->text().trimmed();
        if (text.isEmpty()) {
            return;
        }
        input_->clear();
        emit messageSubmitted(text);
    });
    connect(input_, &QLineEdit::returnPressed, send, &QPushButton::click);
    connect(hintButton_, &QPushButton::clicked, this, &TutorPanel::hintRequested);
}

void TutorPanel::resetTranscript(const QString& greeting)
{
    transcript_->setHtml("");
    appendAssistant(greeting);
}

void TutorPanel::appendUser(const QString& text)
{
    transcript_->append(messageHtml("You", text, "user"));
    transcript_->verticalScrollBar()->setValue(transcript_->verticalScrollBar()->maximum());
}

void TutorPanel::appendAssistant(const QString& text)
{
    transcript_->append(messageHtml("Structure", text, "assistant"));
    transcript_->verticalScrollBar()->setValue(transcript_->verticalScrollBar()->maximum());
}

void TutorPanel::setHintLevel(int level)
{
    hintButton_->setText("Hint " + QString::number(level));
}
