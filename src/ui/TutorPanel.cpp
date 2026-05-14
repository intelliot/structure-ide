#include "ui/TutorPanel.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollBar>
#include <QTextDocument>
#include <QVBoxLayout>

namespace {
QString messageHtml(const QString& speaker, const QString& text, const QString& cssClass)
{
    QString html;
    html += "<div class='" + cssClass + "'>";
    html += "<div class='speaker'>" + speaker.toHtmlEscaped() + "</div>";
    html += "<div class='message-text'>" + text.toHtmlEscaped().replace("\n\n", "<br><br>").replace("\n", "<br>") + "</div>";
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
    transcript_->setStyleSheet("QTextBrowser { background: #10141a; border: 1px solid #2a3039; padding: 10px; }");
    transcript_->document()->setDefaultStyleSheet(R"CSS(
        body { color: #e8ecf1; font-family: -apple-system, BlinkMacSystemFont, sans-serif; font-size: 13px; }
        .assistant, .user { border: 1px solid #29313b; border-radius: 6px; margin: 0 0 10px 0; padding: 9px; }
        .assistant { background: #131a22; }
        .user { background: #17202b; }
        .speaker { color: #9dd6ff; font-weight: 700; margin-bottom: 4px; }
        .message-text { line-height: 1.38; }
    )CSS");
    layout->addWidget(transcript_, 1);

    auto* row = new QHBoxLayout();
    input_ = new QLineEdit(this);
    input_->setPlaceholderText("Ask for feedback, not the answer...");
    auto* send = new QPushButton("Send", this);
    hintButton_ = new QPushButton("Hint 0", this);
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
