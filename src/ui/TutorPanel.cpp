#include "ui/TutorPanel.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QRegularExpression>
#include <QScrollBar>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QVBoxLayout>

namespace {
bool shouldStripInlineDelimiters(const QString& text)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty() || trimmed.size() > 80) {
        return false;
    }

    static const QRegularExpression mathExpression(QStringLiteral(R"((^O\s*\(|\\|[A-Za-z]\s*[\^_]|[<>=+\-*/]|\b(log|sqrt|max|min)\b))"));
    if (mathExpression.match(trimmed).hasMatch()) {
        return true;
    }

    static const QRegularExpression codeExpression(QStringLiteral(
        R"((^[A-Za-z_][A-Za-z0-9_:.\[\]<>]*(\([^)]*\))?$|^\([A-Za-z0-9_:\s,.\[\]<>+\-*/=]+\)$|^[A-Za-z_][A-Za-z0-9_]*(\s*,\s*[A-Za-z_][A-Za-z0-9_]*)+$))"));
    return codeExpression.match(trimmed).hasMatch();
}

QString stripInlineMathDelimiters(const QString& text)
{
    QString normalized = text;

    static const QRegularExpression slashDelimited(QStringLiteral(R"(\\\(([^\\\n]{1,80})\\\))"));
    normalized.replace(slashDelimited, QStringLiteral("\\1"));

    static const QRegularExpression dollarDelimited(QStringLiteral(R"(\$([^$\n]{1,80})\$)"));
    QString output;
    int cursor = 0;
    auto matches = dollarDelimited.globalMatch(normalized);
    while (matches.hasNext()) {
        const QRegularExpressionMatch match = matches.next();
        output += normalized.mid(cursor, match.capturedStart() - cursor);
        const QString inner = match.captured(1);
        output += shouldStripInlineDelimiters(inner) ? inner : match.captured(0);
        cursor = match.capturedEnd();
    }
    output += normalized.mid(cursor);
    return output;
}

QString markdownHtml(const QString& text)
{
    const QString html = QTextDocumentFragment::fromMarkdown(stripInlineMathDelimiters(text)).toHtml();
    const int bodyStart = html.indexOf("<body");
    if (bodyStart < 0) {
        return html;
    }

    const int contentStart = html.indexOf('>', bodyStart);
    const int contentEnd = html.lastIndexOf("</body>");
    if (contentStart < 0 || contentEnd <= contentStart) {
        return html;
    }

    QString fragment = html.mid(contentStart + 1, contentEnd - contentStart - 1).trimmed();
    fragment.remove("<!--StartFragment-->");
    fragment.remove("<!--EndFragment-->");
    return fragment;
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

QString workingText()
{
    return "Structure is thinking...";
}
}

TutorPanel::TutorPanel(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);

    auto* header = new QHBoxLayout();
    header->setContentsMargins(0, 0, 0, 0);
    header->setSpacing(8);

    auto* title = new QLabel("AI Tutor");
    title->setObjectName("PanelTitle");
    hintButton_ = new QPushButton("Hint 0", this);
    hintButton_->setObjectName("HintAction");
    hintButton_->setToolTip("Request the next progressive hint.");
    header->addWidget(title);
    header->addStretch(1);
    header->addWidget(hintButton_);
    layout->addLayout(header);

    transcript_ = new QTextBrowser(this);
    transcript_->setOpenExternalLinks(false);
    transcript_->setFrameShape(QFrame::NoFrame);
    transcript_->setStyleSheet("QTextBrowser { background: #0f141a; border: 1px solid #25303b; border-radius: 6px; padding: 12px; }");
    transcript_->document()->setDefaultStyleSheet(R"CSS(
        body { color: #e8ecf1; font-family: -apple-system, BlinkMacSystemFont, sans-serif; font-size: 13px; }
        .assistant, .user { border: 1px solid #29313b; border-radius: 6px; margin: 0 0 10px 0; padding: 10px; }
        .assistant { background: #121a22; }
        .assistant-streaming { border: 1px solid #49657d; border-radius: 6px; margin: 0 0 10px 0; padding: 10px; background: #121d28; }
        .assistant-streaming .message-text { color: #aeb9c6; font-style: normal; text-decoration: none; }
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
    row->setSpacing(8);
    input_ = new QLineEdit(this);
    input_->setPlaceholderText("Ask feedback...");
    input_->setMinimumHeight(40);
    sendButton_ = new QPushButton(QStringLiteral("↑"), this);
    sendButton_->setObjectName("SendAction");
    sendButton_->setAccessibleName("Send message");
    sendButton_->setToolTip("Send your question or feedback request to the tutor.");
    row->addWidget(input_, 1);
    row->addWidget(sendButton_);
    layout->addLayout(row);

    connect(sendButton_, &QPushButton::clicked, this, [this] {
        const QString text = input_->text().trimmed();
        if (text.isEmpty()) {
            return;
        }
        input_->clear();
        emit messageSubmitted(text);
    });
    connect(input_, &QLineEdit::returnPressed, sendButton_, &QPushButton::click);
    connect(hintButton_, &QPushButton::clicked, this, &TutorPanel::hintRequested);
}

void TutorPanel::resetTranscript(const QString& greeting)
{
    transcriptEntries_.clear();
    streamingEntryIndex_ = -1;
    appendAssistant(greeting);
}

void TutorPanel::appendUser(const QString& text)
{
    appendEntry("You", text, "user");
}

void TutorPanel::appendAssistant(const QString& text)
{
    appendEntry("Structure", text, "assistant");
}

void TutorPanel::beginAssistantStream()
{
    transcriptEntries_.append({"Structure", workingText(), "assistant-streaming"});
    streamingEntryIndex_ = transcriptEntries_.size() - 1;
    renderTranscript();
}

void TutorPanel::updateAssistantStream(const QString& text)
{
    if (streamingEntryIndex_ < 0 || streamingEntryIndex_ >= transcriptEntries_.size()) {
        beginAssistantStream();
    }

    transcriptEntries_[streamingEntryIndex_].text = text.trimmed().isEmpty() ? workingText() : text;
    renderTranscript();
}

void TutorPanel::finishAssistantStream(const QString& text)
{
    if (streamingEntryIndex_ < 0 || streamingEntryIndex_ >= transcriptEntries_.size()) {
        appendAssistant(text);
        return;
    }

    transcriptEntries_[streamingEntryIndex_].text = text.trimmed().isEmpty() ? "No response was returned." : text;
    transcriptEntries_[streamingEntryIndex_].cssClass = "assistant";
    streamingEntryIndex_ = -1;
    renderTranscript();
}

void TutorPanel::setBusy(bool busy)
{
    input_->setEnabled(!busy);
    sendButton_->setEnabled(!busy);
    hintButton_->setEnabled(!busy);
    input_->setPlaceholderText(busy ? "Structure is responding..." : "Ask feedback...");
}

void TutorPanel::appendEntry(const QString& speaker, const QString& text, const QString& cssClass)
{
    transcriptEntries_.append({speaker, text, cssClass});
    renderTranscript();
}

void TutorPanel::renderTranscript()
{
    QScrollBar* scrollBar = transcript_->verticalScrollBar();
    const int previousValue = scrollBar->value();
    const int previousMaximum = scrollBar->maximum();
    const bool wasPinnedToBottom = previousValue >= previousMaximum - 2;

    QString html = "<html><body>";
    for (const TranscriptEntry& entry : transcriptEntries_) {
        html += messageHtml(entry.speaker, entry.text, entry.cssClass);
    }
    html += "</body></html>";
    transcript_->setHtml(html);

    if (wasPinnedToBottom) {
        scrollBar->setValue(scrollBar->maximum());
    } else {
        scrollBar->setValue(qMin(previousValue, scrollBar->maximum()));
    }
}

void TutorPanel::setHintLevel(int level)
{
    hintButton_->setText("Hint " + QString::number(level));
}
