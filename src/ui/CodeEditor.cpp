#include "ui/CodeEditor.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QFrame>
#include <QFontDatabase>
#include <QKeyEvent>
#include <QPainter>
#include <QRegularExpression>
#include <QRegularExpressionMatch>
#include <QResizeEvent>
#include <QScrollBar>
#include <QStringListModel>
#include <QTextBlock>
#include <QTextOption>
#include <utility>

namespace {
QString closingFor(const QString& opener)
{
    if (opener == "(") {
        return ")";
    }
    if (opener == "[") {
        return "]";
    }
    if (opener == "{") {
        return "}";
    }
    if (opener == "\"") {
        return "\"";
    }
    if (opener == "'") {
        return "'";
    }
    return {};
}

QString openingFor(const QString& closer)
{
    if (closer == ")") {
        return "(";
    }
    if (closer == "]") {
        return "[";
    }
    if (closer == "}") {
        return "{";
    }
    if (closer == "\"") {
        return "\"";
    }
    if (closer == "'") {
        return "'";
    }
    return {};
}

bool isCloser(const QString& text)
{
    return text == ")" || text == "]" || text == "}" || text == "\"" || text == "'";
}

bool isOpener(const QString& text)
{
    return text == "(" || text == "[" || text == "{" || text == "\"" || text == "'";
}

bool hasPrimaryModifier(const QKeyEvent* event)
{
    const Qt::KeyboardModifiers modifiers = event->modifiers();
    return modifiers.testFlag(Qt::ControlModifier) || modifiers.testFlag(Qt::MetaModifier);
}

int firstNonWhitespaceColumn(const QString& text)
{
    for (int i = 0; i < text.size(); ++i) {
        if (!text.at(i).isSpace()) {
            return i;
        }
    }
    return text.size();
}

int unindentWidth(const QString& text)
{
    if (text.startsWith('\t')) {
        return 1;
    }

    int spaces = 0;
    while (spaces < text.size() && text.at(spaces) == ' ') {
        ++spaces;
    }
    if (spaces == 0) {
        return 0;
    }

    const int remainder = spaces % 4;
    return remainder == 0 ? qMin(4, spaces) : remainder;
}

bool isCppIncludePrefix(const QString& text)
{
    static const QRegularExpression includePrefixPattern(QStringLiteral(R"(^\s*#\s*include\s*$)"));
    return includePrefixPattern.match(text).hasMatch();
}

bool isCppIncludeAngleBody(const QString& text)
{
    static const QRegularExpression includeAnglePattern(QStringLiteral(R"(^\s*#\s*include\s*<[^>]*$)"));
    return includeAnglePattern.match(text).hasMatch();
}

bool isCppSwitchLabel(const QString& text)
{
    static const QRegularExpression switchLabelPattern(QStringLiteral(R"(^(case\b.+|default)\s*:\s*$)"));
    return switchLabelPattern.match(text).hasMatch();
}

QString pythonSyntaxMessage(const QString& diagnosticsText, int matchEnd)
{
    static const QRegularExpression syntaxPattern(QStringLiteral(R"((SyntaxError|IndentationError|NameError|TypeError):\s*([^\n]+))"));
    const QRegularExpressionMatch match = syntaxPattern.match(diagnosticsText, matchEnd);
    if (!match.hasMatch()) {
        return {};
    }
    return match.captured(1) + ": " + match.captured(2).trimmed();
}
}

class LineNumberArea final : public QWidget {
public:
    explicit LineNumberArea(CodeEditor* editor)
        : QWidget(editor)
        , editor_(editor)
    {
        setObjectName(QStringLiteral("line-number-area"));
    }

    QSize sizeHint() const override
    {
        return QSize(editor_->lineNumberAreaWidth(), 0);
    }

protected:
    void paintEvent(QPaintEvent* event) override
    {
        editor_->lineNumberAreaPaintEvent(event);
    }

private:
    CodeEditor* editor_;
};

class StructureHighlighter final : public QSyntaxHighlighter {
    enum BlockState {
        NormalState = 0,
        CppBlockCommentState,
        PythonTripleSingleState,
        PythonTripleDoubleState,
    };

    enum class SpanKind {
        String,
        Comment,
    };

    struct HighlightSpan {
        int start = 0;
        int length = 0;
        SpanKind kind = SpanKind::String;
    };

public:
    explicit StructureHighlighter(QTextDocument* parent, QString language)
        : QSyntaxHighlighter(parent)
        , language_(std::move(language))
    {
        keywordFormat_.setForeground(QColor("#81a1ff"));
        keywordFormat_.setFontWeight(QFont::DemiBold);
        typeFormat_.setForeground(QColor("#64d2ff"));
        stringFormat_.setForeground(QColor("#ffd479"));
        commentFormat_.setForeground(QColor("#7f8a99"));
        numberFormat_.setForeground(QColor("#a6e3a1"));
        functionFormat_.setForeground(QColor("#f5bde6"));
        preprocessorFormat_.setForeground(QColor("#ff9f7a"));
        preprocessorFormat_.setFontWeight(QFont::DemiBold);
        includeHeaderFormat_.setForeground(QColor("#7ee787"));

        if (language_ == "Python") {
            keywords_ = {
                "and", "as", "assert", "break", "class", "continue", "def", "del", "elif", "else", "except",
                "False", "finally", "for", "from", "global", "if", "import", "in", "is", "lambda", "None",
                "nonlocal", "not", "or", "pass", "raise", "return", "True", "try", "while", "with", "yield",
            };
        } else {
            keywords_ = {
                "alignas", "alignof", "asm", "auto", "break", "case", "catch", "class", "concept", "const",
                "consteval", "constexpr", "constinit", "continue", "co_await", "co_return", "co_yield", "decltype",
                "default", "delete", "do", "else", "enum", "explicit", "export", "extern", "false", "for", "friend",
                "if", "inline", "mutable", "namespace", "new", "noexcept", "nullptr", "operator", "private",
                "protected", "public", "requires", "return", "sizeof", "static", "static_assert", "struct", "switch",
                "template", "this", "thread_local", "throw", "true", "try", "typedef", "typename", "using", "virtual",
                "volatile", "while",
            };
            types_ = {
                "bool", "char", "char8_t", "char16_t", "char32_t", "double", "float", "int", "long", "short",
                "signed", "unsigned", "void", "wchar_t", "array", "deque", "list", "map", "optional", "pair",
                "priority_queue", "queue", "set", "size_t", "stack", "string", "tuple", "unordered_map",
                "unordered_set", "vector",
            };
        }
    }

protected:
    void highlightBlock(const QString& text) override
    {
        setCurrentBlockState(NormalState);

        const QVector<HighlightSpan> spans = language_ == "Python" ? pythonSpans(text) : cppSpans(text);
        highlightCodeRanges(text, spans);

        for (const HighlightSpan& span : spans) {
            if (span.kind == SpanKind::String) {
                setFormat(span.start, span.length, stringFormat_);
            }
        }

        if (language_ != "Python" && previousBlockState() != CppBlockCommentState) {
            highlightPreprocessor(text);
        }

        for (const HighlightSpan& span : spans) {
            if (span.kind == SpanKind::Comment) {
                setFormat(span.start, span.length, commentFormat_);
            }
        }
    }

private:
    QVector<HighlightSpan> cppSpans(const QString& text)
    {
        QVector<HighlightSpan> spans;
        int index = 0;

        if (previousBlockState() == CppBlockCommentState) {
            const int end = text.indexOf(QStringLiteral("*/"));
            if (end < 0) {
                appendSpan(spans, 0, text.size(), SpanKind::Comment);
                setCurrentBlockState(CppBlockCommentState);
                return spans;
            }

            appendSpan(spans, 0, end + 2, SpanKind::Comment);
            index = end + 2;
        }

        while (index < text.size()) {
            if (startsWithAt(text, index, QStringLiteral("/*"))) {
                const int end = text.indexOf(QStringLiteral("*/"), index + 2);
                if (end < 0) {
                    appendSpan(spans, index, text.size() - index, SpanKind::Comment);
                    setCurrentBlockState(CppBlockCommentState);
                    return spans;
                }

                appendSpan(spans, index, end + 2 - index, SpanKind::Comment);
                index = end + 2;
                continue;
            }

            if (startsWithAt(text, index, QStringLiteral("//"))) {
                appendSpan(spans, index, text.size() - index, SpanKind::Comment);
                return spans;
            }

            const QChar ch = text.at(index);
            if (ch == '"' || ch == '\'') {
                const int length = quotedStringLength(text, index);
                appendSpan(spans, index, length, SpanKind::String);
                index += length;
                continue;
            }

            ++index;
        }

        return spans;
    }

    QVector<HighlightSpan> pythonSpans(const QString& text)
    {
        QVector<HighlightSpan> spans;
        int index = 0;

        if (previousBlockState() == PythonTripleSingleState || previousBlockState() == PythonTripleDoubleState) {
            const QString marker = previousBlockState() == PythonTripleSingleState
                ? QStringLiteral("'''")
                : QStringLiteral("\"\"\"");
            const int end = text.indexOf(marker);
            if (end < 0) {
                appendSpan(spans, 0, text.size(), SpanKind::String);
                setCurrentBlockState(previousBlockState());
                return spans;
            }

            appendSpan(spans, 0, end + marker.size(), SpanKind::String);
            index = end + marker.size();
        }

        while (index < text.size()) {
            if (text.at(index) == '#') {
                appendSpan(spans, index, text.size() - index, SpanKind::Comment);
                return spans;
            }

            if (startsWithAt(text, index, QStringLiteral("'''"))
                || startsWithAt(text, index, QStringLiteral("\"\"\""))) {
                const QString marker = text.mid(index, 3);
                const int end = text.indexOf(marker, index + marker.size());
                if (end < 0) {
                    appendSpan(spans, index, text.size() - index, SpanKind::String);
                    setCurrentBlockState(marker == QStringLiteral("'''")
                            ? PythonTripleSingleState
                            : PythonTripleDoubleState);
                    return spans;
                }

                appendSpan(spans, index, end + marker.size() - index, SpanKind::String);
                index = end + marker.size();
                continue;
            }

            const QChar ch = text.at(index);
            if (ch == '"' || ch == '\'') {
                const int length = quotedStringLength(text, index);
                appendSpan(spans, index, length, SpanKind::String);
                index += length;
                continue;
            }

            ++index;
        }

        return spans;
    }

    void highlightCodeRanges(const QString& text, const QVector<HighlightSpan>& protectedSpans)
    {
        int start = 0;
        for (const HighlightSpan& span : protectedSpans) {
            if (start < span.start) {
                highlightCodeRange(text, start, span.start);
            }
            start = qMax(start, span.start + span.length);
        }

        if (start < text.size()) {
            highlightCodeRange(text, start, text.size());
        }
    }

    void highlightCodeRange(const QString& text, int start, int end)
    {
        for (const QString& keyword : keywords_) {
            highlightWord(text, keyword, keywordFormat_, start, end);
        }
        for (const QString& type : types_) {
            highlightWord(text, type, typeFormat_, start, end);
        }

        static const QRegularExpression numberPattern(QStringLiteral(R"(\b(?:0[xX][0-9A-Fa-f]+|\d+(?:\.\d+)?)\b)"));
        auto numberIt = numberPattern.globalMatch(text, start);
        while (numberIt.hasNext()) {
            const auto match = numberIt.next();
            if (match.capturedStart() >= end) {
                break;
            }
            if (match.capturedEnd() <= end) {
                setFormat(match.capturedStart(), match.capturedLength(), numberFormat_);
            }
        }

        static const QRegularExpression functionPattern(QStringLiteral(R"(\b[A-Za-z_][A-Za-z0-9_]*(?=\())"));
        auto functionIt = functionPattern.globalMatch(text, start);
        while (functionIt.hasNext()) {
            const auto match = functionIt.next();
            if (match.capturedStart() >= end) {
                break;
            }
            if (match.capturedEnd() > end) {
                continue;
            }

            const QString functionName = match.captured(0);
            if (keywords_.contains(functionName) || types_.contains(functionName)) {
                continue;
            }
            setFormat(match.capturedStart(), match.capturedLength(), functionFormat_);
        }
    }

    void highlightPreprocessor(const QString& text)
    {
        static const QRegularExpression includePattern(R"(^(\s*#\s*include)\s*([<"][^>"]+[>"]))");
        const QRegularExpressionMatch includeMatch = includePattern.match(text);
        if (includeMatch.hasMatch()) {
            setFormat(includeMatch.capturedStart(1), includeMatch.capturedLength(1), preprocessorFormat_);
            setFormat(includeMatch.capturedStart(2), includeMatch.capturedLength(2), includeHeaderFormat_);
            return;
        }

        static const QRegularExpression directivePattern(R"(^\s*#\s*[A-Za-z_][A-Za-z0-9_]*)");
        const QRegularExpressionMatch directiveMatch = directivePattern.match(text);
        if (directiveMatch.hasMatch()) {
            setFormat(directiveMatch.capturedStart(), directiveMatch.capturedLength(), preprocessorFormat_);
        }
    }

    void highlightWord(const QString& text, const QString& word, const QTextCharFormat& format, int start, int end)
    {
        QRegularExpression pattern("\\b" + QRegularExpression::escape(word) + "\\b");
        auto it = pattern.globalMatch(text, start);
        while (it.hasNext()) {
            const auto match = it.next();
            if (match.capturedStart() >= end) {
                break;
            }
            if (match.capturedEnd() <= end) {
                setFormat(match.capturedStart(), match.capturedLength(), format);
            }
        }
    }

    static void appendSpan(QVector<HighlightSpan>& spans, int start, int length, SpanKind kind)
    {
        if (length <= 0) {
            return;
        }
        spans.append(HighlightSpan {start, length, kind});
    }

    static bool startsWithAt(const QString& text, int index, const QString& needle)
    {
        return index >= 0
            && index + needle.size() <= text.size()
            && text.mid(index, needle.size()) == needle;
    }

    static int quotedStringLength(const QString& text, int start)
    {
        const QChar quote = text.at(start);
        bool escaped = false;
        int index = start + 1;
        while (index < text.size()) {
            const QChar ch = text.at(index);
            if (escaped) {
                escaped = false;
            } else if (ch == '\\') {
                escaped = true;
            } else if (ch == quote) {
                ++index;
                break;
            }
            ++index;
        }
        return index - start;
    }

    QString language_;
    QStringList keywords_;
    QStringList types_;
    QTextCharFormat keywordFormat_;
    QTextCharFormat typeFormat_;
    QTextCharFormat stringFormat_;
    QTextCharFormat commentFormat_;
    QTextCharFormat numberFormat_;
    QTextCharFormat functionFormat_;
    QTextCharFormat preprocessorFormat_;
    QTextCharFormat includeHeaderFormat_;
};

CodeEditor::CodeEditor(QWidget* parent)
    : QPlainTextEdit(parent)
{
    lineNumberArea_ = new LineNumberArea(this);

    QFont font("SF Mono");
    font.setStyleHint(QFont::Monospace);
    font.setFixedPitch(true);
    font.setPointSize(13);
    setFont(font);

    QFont gutterFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    gutterFont.setStyleHint(QFont::Monospace);
    gutterFont.setFixedPitch(true);
    gutterFont.setPointSize(font.pointSize());
    lineNumberArea_->setFont(gutterFont);

    setTabStopDistance(QFontMetricsF(font).horizontalAdvance(' ') * 4);
    setFrameShape(QFrame::NoFrame);
    setLineWrapMode(QPlainTextEdit::WidgetWidth);
    setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setStyleSheet("QPlainTextEdit { background: #0a0f14; border: 0; color: #e8ecf1; padding: 8px; selection-background-color: #005f3b; }");

    completer_ = new QCompleter(this);
    completer_->setWidget(this);
    completer_->setCompletionMode(QCompleter::PopupCompletion);
    completer_->setCaseSensitivity(Qt::CaseInsensitive);
    completer_->popup()->setStyleSheet("background: #151a21; color: #e8ecf1;");
    completer_->popup()->installEventFilter(this);
    completer_->popup()->viewport()->installEventFilter(this);
    connect(completer_, QOverload<const QString&>::of(&QCompleter::activated), this, &CodeEditor::insertCompletion);

    connect(this, &CodeEditor::blockCountChanged, this, &CodeEditor::updateLineNumberAreaWidth);
    connect(this, &CodeEditor::updateRequest, this, &CodeEditor::updateLineNumberArea);
    connect(this, &CodeEditor::cursorPositionChanged, this, &CodeEditor::updateExtraSelections);
    connect(this, &QPlainTextEdit::textChanged, this, [this] {
        if (diagnostics_.isEmpty()) {
            return;
        }
        diagnostics_.clear();
        lineNumberArea_->setToolTip({});
        updateExtraSelections();
        lineNumberArea_->update();
    });

    setLanguage("C++");
    updateLineNumberAreaWidth(0);
    updateExtraSelections();
}

bool CodeEditor::eventFilter(QObject* watched, QEvent* event)
{
    if (completer_ != nullptr
        && (watched == completer_->popup() || watched == completer_->popup()->viewport())
        && event->type() == QEvent::KeyPress) {
        auto* keyEvent = static_cast<QKeyEvent*>(event);
        if (handleCompletionPopupKey(keyEvent)) {
            return true;
        }
    }

    return QPlainTextEdit::eventFilter(watched, event);
}

void CodeEditor::setLanguage(const QString& language)
{
    language_ = language;
    delete highlighter_;
    highlighter_ = new StructureHighlighter(document(), language_);
    refreshCompleter();
}

QString CodeEditor::language() const
{
    return language_;
}

void CodeEditor::setCompilerDiagnostics(const QString& diagnosticsText)
{
    diagnostics_.clear();

    static const QRegularExpression compilerPattern(
        QStringLiteral(R"((?:^|\n)[^\n]*(?:main\.(?:cpp|cc|cxx|py)|<stdin>):(\d+)(?::(\d+))?:\s*(fatal error|error|warning|note)?:?\s*([^\n]*))"));
    auto compilerIt = compilerPattern.globalMatch(diagnosticsText);
    while (compilerIt.hasNext()) {
        const QRegularExpressionMatch match = compilerIt.next();
        Diagnostic diagnostic;
        diagnostic.lineNumber = match.captured(1).toInt();
        diagnostic.columnNumber = match.captured(2).toInt();
        diagnostic.severity = match.captured(3).trimmed();
        diagnostic.message = match.captured(4).trimmed();
        if (diagnostic.severity.isEmpty()) {
            diagnostic.severity = QStringLiteral("diagnostic");
        }
        if (diagnostic.message.isEmpty()) {
            diagnostic.message = diagnostic.severity;
        }
        diagnostics_.append(diagnostic);
    }

    static const QRegularExpression pythonFilePattern(QStringLiteral(R"(File "[^"]*main\.py", line (\d+))"));
    auto pythonIt = pythonFilePattern.globalMatch(diagnosticsText);
    while (pythonIt.hasNext()) {
        const QRegularExpressionMatch match = pythonIt.next();
        const int lineNumber = match.captured(1).toInt();
        bool alreadyTracked = false;
        for (const Diagnostic& diagnostic : diagnostics_) {
            if (diagnostic.lineNumber == lineNumber) {
                alreadyTracked = true;
                break;
            }
        }
        if (alreadyTracked) {
            continue;
        }

        Diagnostic diagnostic;
        diagnostic.lineNumber = lineNumber;
        diagnostic.severity = QStringLiteral("error");
        diagnostic.message = pythonSyntaxMessage(diagnosticsText, match.capturedEnd());
        if (diagnostic.message.isEmpty()) {
            diagnostic.message = QStringLiteral("Python reported an error on this line.");
        }
        diagnostics_.append(diagnostic);
    }

    if (!diagnostics_.isEmpty()) {
        const Diagnostic& first = diagnostics_.first();
        lineNumberArea_->setToolTip("Line " + QString::number(first.lineNumber) + ": " + first.message);
    } else {
        lineNumberArea_->setToolTip({});
    }

    updateExtraSelections();
    lineNumberArea_->update();
}

void CodeEditor::clearDiagnostics()
{
    if (diagnostics_.isEmpty()) {
        return;
    }

    diagnostics_.clear();
    lineNumberArea_->setToolTip({});
    updateExtraSelections();
    lineNumberArea_->update();
}

int CodeEditor::diagnosticCount() const
{
    return diagnostics_.size();
}

QString CodeEditor::diagnosticMessageForLine(int lineNumber) const
{
    for (const Diagnostic& diagnostic : diagnostics_) {
        if (diagnostic.lineNumber == lineNumber) {
            return diagnostic.message;
        }
    }
    return {};
}

int CodeEditor::lineNumberAreaWidth() const
{
    const QFontMetrics gutterMetrics(lineNumberArea_->font());
    int digits = 1;
    int max = qMax(1, blockCount());
    while (max >= 10) {
        max /= 10;
        ++digits;
    }
    return 14 + gutterMetrics.horizontalAdvance(QLatin1Char('9')) * digits;
}

void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent* event)
{
    QPainter painter(lineNumberArea_);
    painter.setFont(lineNumberArea_->font());
    painter.fillRect(event->rect(), QColor("#121821"));
    const QFontMetrics gutterMetrics(lineNumberArea_->font());

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            if (!diagnosticMessageForLine(blockNumber + 1).isEmpty()) {
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor("#ff5f6d"));
                const int markerSize = 7;
                const int markerY = top + qMax(0, (gutterMetrics.height() - markerSize) / 2);
                painter.drawEllipse(QRect(5, markerY, markerSize, markerSize));
            }

            painter.setPen(QColor("#697386"));
            painter.drawText(0, top, lineNumberArea_->width() - 5, gutterMetrics.height(),
                             Qt::AlignRight, QString::number(blockNumber + 1));
        }

        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
}

void CodeEditor::resizeEvent(QResizeEvent* event)
{
    QPlainTextEdit::resizeEvent(event);
    const QRect cr = contentsRect();
    lineNumberArea_->setGeometry(QRect(cr.left(), cr.top(), lineNumberAreaWidth(), cr.height()));
}

void CodeEditor::keyPressEvent(QKeyEvent* event)
{
    if (handleCompletionPopupKey(event)) {
        return;
    }

    if (handleLineActionShortcut(event)) {
        return;
    }

    if (hasPrimaryModifier(event) && event->key() == Qt::Key_Slash) {
        toggleLineComment();
        return;
    }

    if (hasPrimaryModifier(event) && event->key() == Qt::Key_BracketRight) {
        indentSelectedLines(true);
        return;
    }

    if (hasPrimaryModifier(event) && event->key() == Qt::Key_BracketLeft) {
        indentSelectedLines(false);
        return;
    }

    if (event->key() == Qt::Key_Backspace && handleSmartBackspace()) {
        return;
    }

    if (event->key() == Qt::Key_Backtab || (event->key() == Qt::Key_Tab && event->modifiers().testFlag(Qt::ShiftModifier))) {
        indentSelectedLines(false);
        return;
    }

    if (event->key() == Qt::Key_Tab) {
        if (textCursor().hasSelection()) {
            indentSelectedLines(true);
        } else {
            insertPlainText("    ");
        }
        return;
    }

    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        handleSmartNewline();
        return;
    }

    const QString text = event->text();
    if (handleSmartBlockComment(text)
        || handleSmartAngleCloser(text)
        || handleSmartCloser(text)
        || handleSmartAngleOpener(text)
        || handleSmartOpener(text)) {
        return;
    }

    const Qt::KeyboardModifiers modifiers = event->modifiers();
    const bool shortcut = ((modifiers & Qt::ControlModifier) && event->key() == Qt::Key_Space)
        || ((modifiers & Qt::MetaModifier) && event->key() == Qt::Key_I)
        || ((modifiers & Qt::AltModifier) && event->key() == Qt::Key_Escape);
    if (!shortcut) {
        QPlainTextEdit::keyPressEvent(event);
    }

    const QString completionPrefix = textUnderCursor();
    if (completionPrefix.length() < 2 && !shortcut) {
        completer_->popup()->hide();
        return;
    }

    if (completionPrefix != completer_->completionPrefix()) {
        completer_->setCompletionPrefix(completionPrefix);
        completer_->popup()->setCurrentIndex(completer_->completionModel()->index(0, 0));
    }
    QRect cr = cursorRect();
    cr.setWidth(completer_->popup()->sizeHintForColumn(0) + completer_->popup()->verticalScrollBar()->sizeHint().width());
    completer_->complete(cr);
}

void CodeEditor::updateLineNumberAreaWidth(int)
{
    setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}

void CodeEditor::updateExtraSelections()
{
    QList<QTextEdit::ExtraSelection> selections;
    if (!isReadOnly()) {
        QTextEdit::ExtraSelection line;
        line.format.setBackground(QColor("#121821"));
        line.format.setProperty(QTextFormat::FullWidthSelection, true);
        line.cursor = textCursor();
        line.cursor.clearSelection();
        selections.append(line);
    }

    for (const Diagnostic& diagnostic : diagnostics_) {
        const QTextBlock block = document()->findBlockByNumber(diagnostic.lineNumber - 1);
        if (!block.isValid()) {
            continue;
        }

        QTextEdit::ExtraSelection selection;
        selection.format.setBackground(QColor("#3a171d"));
        selection.format.setForeground(QColor("#f6d7dc"));
        selection.format.setProperty(QTextFormat::FullWidthSelection, true);
        selection.cursor = QTextCursor(block);
        selection.cursor.clearSelection();
        selections.append(selection);
    }

    setExtraSelections(selections);
}

void CodeEditor::updateLineNumberArea(const QRect& rect, int dy)
{
    if (dy) {
        lineNumberArea_->scroll(0, dy);
    } else {
        lineNumberArea_->update(0, rect.y(), lineNumberArea_->width(), rect.height());
    }

    if (rect.contains(viewport()->rect())) {
        updateLineNumberAreaWidth(0);
    }
}

bool CodeEditor::handleSmartBackspace()
{
    QTextCursor cursor = textCursor();
    if (cursor.hasSelection() || cursor.position() == 0) {
        return false;
    }

    if (cursor.position() < document()->characterCount() - 1) {
        QTextCursor previous = cursor;
        previous.movePosition(QTextCursor::PreviousCharacter, QTextCursor::KeepAnchor);
        const QString before = previous.selectedText();

        QTextCursor next = cursor;
        next.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
        const QString after = next.selectedText();

        if (closingFor(before) == after) {
            cursor.beginEditBlock();
            next.removeSelectedText();
            cursor.deletePreviousChar();
            cursor.endEditBlock();
            setTextCursor(cursor);
            return true;
        }
    }

    return handleSmartIndentBackspace();
}

bool CodeEditor::handleSmartIndentBackspace()
{
    QTextCursor cursor = textCursor();
    const int column = cursor.positionInBlock();
    if (cursor.hasSelection() || column <= 0) {
        return false;
    }

    const QString beforeCursor = cursor.block().text().left(column);
    if (!beforeCursor.trimmed().isEmpty()) {
        return false;
    }

    int removeLength = 1;
    if (beforeCursor.endsWith('\t')) {
        removeLength = 1;
    } else {
        const int targetColumn = column % 4 == 0 ? column - 4 : column - (column % 4);
        removeLength = column - qMax(0, targetColumn);
    }

    cursor.setPosition(cursor.position() - removeLength, QTextCursor::KeepAnchor);
    cursor.removeSelectedText();
    setTextCursor(cursor);
    return true;
}

bool CodeEditor::handleSmartAngleCloser(const QString& text)
{
    if (text != ">" || language_ == "Python") {
        return false;
    }

    QTextCursor cursor = textCursor();
    if (cursor.hasSelection() || cursor.position() >= document()->characterCount() - 1) {
        return false;
    }

    QTextCursor next = cursor;
    next.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
    if (next.selectedText() != ">") {
        return false;
    }

    const QString beforeCursor = cursor.block().text().left(cursor.positionInBlock());
    if (!isCppIncludeAngleBody(beforeCursor)) {
        return false;
    }

    cursor.movePosition(QTextCursor::NextCharacter);
    setTextCursor(cursor);
    return true;
}

bool CodeEditor::handleSmartAngleOpener(const QString& text)
{
    if (text != "<" || language_ == "Python") {
        return false;
    }

    QTextCursor cursor = textCursor();
    if (cursor.hasSelection()) {
        return false;
    }

    const QString beforeCursor = cursor.block().text().left(cursor.positionInBlock());
    if (!isCppIncludePrefix(beforeCursor)) {
        return false;
    }

    cursor.insertText("<>");
    cursor.movePosition(QTextCursor::PreviousCharacter);
    setTextCursor(cursor);
    return true;
}

bool CodeEditor::handleSmartBlockComment(const QString& text)
{
    if (text != "*" || language_ == "Python") {
        return false;
    }

    QTextCursor cursor = textCursor();
    if (cursor.hasSelection() || cursor.position() == 0) {
        return false;
    }

    QTextCursor previous = cursor;
    previous.movePosition(QTextCursor::PreviousCharacter, QTextCursor::KeepAnchor);
    if (previous.selectedText() != "/") {
        return false;
    }

    const int cursorStart = cursor.position();
    cursor.insertText("*  */");
    cursor.setPosition(cursorStart + 2);
    setTextCursor(cursor);
    return true;
}

bool CodeEditor::handleSmartCloser(const QString& text)
{
    if (!isCloser(text)) {
        return false;
    }

    QTextCursor cursor = textCursor();
    if (cursor.hasSelection()) {
        return false;
    }

    if (text == "}") {
        const QString beforeCursor = cursor.block().text().left(cursor.positionInBlock());
        const QString afterCursor = cursor.block().text().mid(cursor.positionInBlock());
        if (beforeCursor.trimmed().isEmpty() && afterCursor.trimmed().isEmpty()) {
            const int removeLength = unindentWidth(beforeCursor);
            if (removeLength > 0) {
                cursor.setPosition(cursor.position() - removeLength, QTextCursor::KeepAnchor);
                cursor.removeSelectedText();
                setTextCursor(cursor);
                cursor = textCursor();
            }
        }
    }

    if (cursor.position() >= document()->characterCount() - 1) {
        return false;
    }

    QTextCursor next = cursor;
    next.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
    if (next.selectedText() != text) {
        return false;
    }

    const QString opener = openingFor(text);
    if (opener.isEmpty()) {
        return false;
    }

    if (opener != text && unmatchedOpenersBeforeCursor(opener, text) > consecutiveClosersFromCursor(text)) {
        return false;
    }

    cursor.movePosition(QTextCursor::NextCharacter);
    setTextCursor(cursor);
    return true;
}

int CodeEditor::unmatchedOpenersBeforeCursor(const QString& opener, const QString& closer) const
{
    if (opener.size() != 1 || closer.size() != 1) {
        return 0;
    }

    const QString text = document()->toPlainText();
    const int cursorPosition = qMin(textCursor().position(), text.size());
    const QChar openerChar = opener.at(0);
    const QChar closerChar = closer.at(0);

    int depth = 0;
    for (int i = 0; i < cursorPosition; ++i) {
        const QChar ch = text.at(i);
        if (ch == openerChar) {
            ++depth;
        } else if (ch == closerChar && depth > 0) {
            --depth;
        }
    }

    return depth;
}

bool CodeEditor::hasUnmatchedCloserAfterCursor(const QString& opener, const QString& closer) const
{
    if (opener.size() != 1 || closer.size() != 1) {
        return false;
    }

    const QString text = document()->toPlainText();
    const int cursorPosition = qMin(textCursor().position(), text.size());
    const QChar openerChar = opener.at(0);
    const QChar closerChar = closer.at(0);
    const int currentIndent = firstNonWhitespaceColumn(textCursor().block().text());

    int depth = 0;
    for (int i = cursorPosition; i < text.size(); ++i) {
        const QChar ch = text.at(i);
        if (ch == openerChar) {
            ++depth;
        } else if (ch == closerChar) {
            if (depth == 0) {
                const QTextBlock block = document()->findBlock(i);
                const int closerIndent = block.isValid() ? firstNonWhitespaceColumn(block.text()) : currentIndent;
                return closerIndent >= currentIndent;
            }
            --depth;
        }
    }

    return false;
}

int CodeEditor::consecutiveClosersFromCursor(const QString& closer) const
{
    if (closer.size() != 1) {
        return 0;
    }

    const QString text = document()->toPlainText();
    int position = qMin(textCursor().position(), text.size());
    int count = 0;
    while (position < text.size() && text.at(position) == closer.at(0)) {
        ++count;
        ++position;
    }
    return count;
}

bool CodeEditor::handleCompletionPopupKey(QKeyEvent* event)
{
    if (!completer_->popup()->isVisible()) {
        return false;
    }

    if (event->modifiers().testFlag(Qt::AltModifier)
        && (event->key() == Qt::Key_Up || event->key() == Qt::Key_Down)) {
        completer_->popup()->hide();
        setFocus(Qt::OtherFocusReason);
        if (event->modifiers().testFlag(Qt::ShiftModifier)) {
            copySelectedLines(event->key() == Qt::Key_Down);
        } else {
            moveSelectedLines(event->key() == Qt::Key_Down);
        }
        return true;
    }

    switch (event->key()) {
    case Qt::Key_Escape:
        completer_->popup()->hide();
        return true;
    case Qt::Key_Return:
    case Qt::Key_Enter:
    case Qt::Key_Tab: {
        if (event->key() == Qt::Key_Tab && event->modifiers().testFlag(Qt::ShiftModifier)) {
            completer_->popup()->hide();
            indentSelectedLines(false);
            return true;
        }

        const QString completion = completer_->currentCompletion();
        completer_->popup()->hide();
        if (!completion.isEmpty()) {
            insertCompletion(completion);
            return true;
        }
        return false;
    }
    case Qt::Key_Up:
    case Qt::Key_Down:
    case Qt::Key_Left:
    case Qt::Key_Right:
    case Qt::Key_Home:
    case Qt::Key_End:
    case Qt::Key_PageUp:
    case Qt::Key_PageDown:
        completer_->popup()->hide();
        setFocus(Qt::OtherFocusReason);
        QPlainTextEdit::keyPressEvent(event);
        return true;
    default:
        return false;
    }
}

bool CodeEditor::handleLineActionShortcut(QKeyEvent* event)
{
    const bool alt = event->modifiers().testFlag(Qt::AltModifier);
    const bool shift = event->modifiers().testFlag(Qt::ShiftModifier);
    const bool primary = hasPrimaryModifier(event);

    if (alt && !primary && (event->key() == Qt::Key_Up || event->key() == Qt::Key_Down)) {
        completer_->popup()->hide();
        if (shift) {
            copySelectedLines(event->key() == Qt::Key_Down);
        } else {
            moveSelectedLines(event->key() == Qt::Key_Down);
        }
        return true;
    }

    if (primary && !alt && event->key() == Qt::Key_L) {
        completer_->popup()->hide();
        selectCurrentLine();
        return true;
    }

    if (primary && shift && !alt && event->key() == Qt::Key_K) {
        completer_->popup()->hide();
        deleteSelectedLines();
        return true;
    }

    return false;
}

bool CodeEditor::handleSmartNewline()
{
    QTextCursor cursor = textCursor();
    if (cursor.hasSelection()) {
        cursor.removeSelectedText();
    }

    const QString blockText = cursor.block().text();
    const int positionInBlock = cursor.positionInBlock();
    const QString beforeCursor = blockText.left(positionInBlock);
    const QString afterCursor = blockText.mid(positionInBlock);
    const QString baseIndent = currentLineIndent();

    QString childIndent = baseIndent;
    const QString trimmedBefore = beforeCursor.trimmed();
    const bool opensBlock = trimmedBefore.endsWith("{")
        || trimmedBefore.endsWith("[")
        || trimmedBefore.endsWith("(")
        || (language_ != "Python" && isCppSwitchLabel(trimmedBefore))
        || (language_ == "Python" && trimmedBefore.endsWith(":"));
    if (opensBlock) {
        childIndent += "    ";
    }

    const bool splitPair = (trimmedBefore.endsWith("{") && afterCursor.trimmed().startsWith("}"))
        || (trimmedBefore.endsWith("[") && afterCursor.trimmed().startsWith("]"))
        || (trimmedBefore.endsWith("(") && afterCursor.trimmed().startsWith(")"));

    const int cursorStart = cursor.position();
    if (splitPair) {
        const QString insertion = "\n" + childIndent + "\n" + baseIndent;
        cursor.insertText(insertion);
        cursor.setPosition(cursorStart + 1 + childIndent.length());
    } else {
        const QString insertion = "\n" + childIndent;
        cursor.insertText(insertion);
        cursor.setPosition(cursorStart + insertion.length());
    }

    setTextCursor(cursor);
    return true;
}

bool CodeEditor::handleSmartOpener(const QString& text)
{
    if (!isOpener(text)) {
        return false;
    }

    const QString closer = closingFor(text);
    if (closer.isEmpty()) {
        return false;
    }

    QTextCursor cursor = textCursor();
    if (cursor.hasSelection()) {
        const QString selected = cursor.selectedText();
        cursor.insertText(text + selected + closer);
        cursor.setPosition(cursor.position() - closer.length());
        setTextCursor(cursor);
        return true;
    }

    if (text == "\"" || text == "'") {
        if (cursor.position() > 0) {
            QTextCursor previous = cursor;
            previous.movePosition(QTextCursor::PreviousCharacter, QTextCursor::KeepAnchor);
            const QString previousText = previous.selectedText();
            const QChar previousChar = previousText.isEmpty() ? QChar() : previousText.at(0);
            if (previousText == "\\" || previousChar.isLetterOrNumber() || previousChar == '_') {
                return false;
            }
        }

        if (cursor.position() < document()->characterCount() - 1) {
            QTextCursor next = cursor;
            next.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
            const QString nextText = next.selectedText();
            const QChar nextChar = nextText.isEmpty() ? QChar() : nextText.at(0);
            if (nextChar.isLetterOrNumber() || nextChar == '_') {
                return false;
            }
        }
    }

    if (text == "{" && hasUnmatchedCloserAfterCursor(text, closer)) {
        cursor.insertText(text);
        setTextCursor(cursor);
        return true;
    }

    cursor.insertText(text + closer);
    cursor.movePosition(QTextCursor::PreviousCharacter);
    setTextCursor(cursor);
    return true;
}

void CodeEditor::indentSelectedLines(bool indent)
{
    const QTextCursor original = textCursor();
    const bool hadSelection = original.hasSelection();
    const int originalBlockNumber = original.block().blockNumber();
    const int originalColumn = original.positionInBlock();
    const QPair<int, int> blocks = selectedBlockNumbers();
    int cursorDelta = 0;

    QTextCursor edit(document());
    edit.beginEditBlock();
    for (int blockNumber = blocks.first; blockNumber <= blocks.second; ++blockNumber) {
        const QTextBlock block = document()->findBlockByNumber(blockNumber);
        if (!block.isValid()) {
            continue;
        }

        if (indent) {
            edit.setPosition(block.position());
            edit.insertText("    ");
            if (blockNumber == originalBlockNumber) {
                cursorDelta += 4;
            }
            continue;
        }

        const int removeLength = unindentWidth(block.text());
        if (removeLength <= 0) {
            continue;
        }

        edit.setPosition(block.position());
        edit.setPosition(block.position() + removeLength, QTextCursor::KeepAnchor);
        edit.removeSelectedText();
        if (blockNumber == originalBlockNumber) {
            cursorDelta -= qMin(removeLength, originalColumn);
        }
    }
    edit.endEditBlock();

    if (hadSelection) {
        const QTextBlock firstBlock = document()->findBlockByNumber(blocks.first);
        const QTextBlock lastBlock = document()->findBlockByNumber(blocks.second);
        if (firstBlock.isValid() && lastBlock.isValid()) {
            QTextCursor selection(firstBlock);
            selection.setPosition(firstBlock.position());
            selection.setPosition(qMax(firstBlock.position(), lastBlock.position() + lastBlock.length() - 1),
                                  QTextCursor::KeepAnchor);
            setTextCursor(selection);
        }
        return;
    }

    const QTextBlock currentBlock = document()->findBlockByNumber(originalBlockNumber);
    if (currentBlock.isValid()) {
        QTextCursor restored(currentBlock);
        restored.setPosition(currentBlock.position() + qMax(0, originalColumn + cursorDelta));
        setTextCursor(restored);
    }
}

void CodeEditor::moveSelectedLines(bool down)
{
    const QPair<int, int> blocks = selectedBlockNumbers();
    if ((!down && blocks.first <= 0) || (down && blocks.second >= blockCount() - 1)) {
        return;
    }

    const QTextCursor original = textCursor();
    const bool hadSelection = original.hasSelection();
    const int originalBlockNumber = original.block().blockNumber();
    const int originalColumn = original.positionInBlock();
    const int selectedBlockCount = blocks.second - blocks.first + 1;
    QStringList lines = toPlainText().split('\n', Qt::KeepEmptyParts);
    if (blocks.first < 0 || blocks.second >= lines.size()) {
        return;
    }

    const QStringList selectedLines = lines.mid(blocks.first, selectedBlockCount);
    for (int i = 0; i < selectedBlockCount; ++i) {
        lines.removeAt(blocks.first);
    }

    const int insertIndex = down ? blocks.first + 1 : blocks.first - 1;
    for (int i = 0; i < selectedLines.size(); ++i) {
        lines.insert(insertIndex + i, selectedLines.at(i));
    }

    QTextCursor edit(document());
    edit.beginEditBlock();
    edit.select(QTextCursor::Document);
    edit.insertText(lines.join('\n'));
    edit.endEditBlock();

    const int targetFirstBlock = down ? blocks.first + 1 : blocks.first - 1;
    if (hadSelection) {
        selectBlockRange(targetFirstBlock, targetFirstBlock + selectedBlockCount - 1);
    } else {
        restoreCursorToBlockColumn(down ? originalBlockNumber + 1 : originalBlockNumber - 1, originalColumn);
    }
}

void CodeEditor::copySelectedLines(bool down)
{
    const QPair<int, int> blocks = selectedBlockNumbers();
    const QTextCursor original = textCursor();
    const bool hadSelection = original.hasSelection();
    const int originalBlockNumber = original.block().blockNumber();
    const int originalColumn = original.positionInBlock();
    const int copiedBlockCount = blocks.second - blocks.first + 1;
    QStringList lines = toPlainText().split('\n', Qt::KeepEmptyParts);
    if (blocks.first < 0 || blocks.second >= lines.size()) {
        return;
    }

    const QStringList copiedLines = lines.mid(blocks.first, copiedBlockCount);
    const int insertIndex = down ? blocks.second + 1 : blocks.first;
    for (int i = 0; i < copiedLines.size(); ++i) {
        lines.insert(insertIndex + i, copiedLines.at(i));
    }

    QTextCursor edit(document());
    edit.beginEditBlock();
    edit.select(QTextCursor::Document);
    edit.insertText(lines.join('\n'));
    edit.endEditBlock();

    if (hadSelection) {
        const int copiedFirstBlock = down ? blocks.first + copiedBlockCount : blocks.first;
        selectBlockRange(copiedFirstBlock, copiedFirstBlock + copiedBlockCount - 1);
    } else {
        restoreCursorToBlockColumn(down ? originalBlockNumber + copiedBlockCount : originalBlockNumber, originalColumn);
    }
}

void CodeEditor::deleteSelectedLines()
{
    const QPair<int, int> blocks = selectedBlockNumbers();
    const int removedBlockCount = blocks.second - blocks.first + 1;
    QStringList lines = toPlainText().split('\n', Qt::KeepEmptyParts);
    if (blocks.first < 0 || blocks.second >= lines.size()) {
        return;
    }

    for (int i = 0; i < removedBlockCount; ++i) {
        lines.removeAt(blocks.first);
    }

    QTextCursor edit(document());
    edit.beginEditBlock();
    edit.select(QTextCursor::Document);
    edit.insertText(lines.join('\n'));
    edit.endEditBlock();

    if (lines.isEmpty() || document()->isEmpty()) {
        restoreCursorToBlockColumn(0, 0);
    } else {
        restoreCursorToBlockColumn(qMin(blocks.first, blockCount() - 1), 0);
    }
}

void CodeEditor::selectCurrentLine()
{
    const int blockNumber = textCursor().block().blockNumber();
    selectBlockRange(blockNumber, blockNumber);
}

void CodeEditor::toggleLineComment()
{
    const QString prefix = language_ == "Python" ? QStringLiteral("#") : QStringLiteral("//");
    const QTextCursor original = textCursor();
    const bool hadSelection = original.hasSelection();
    const int originalBlockNumber = original.block().blockNumber();
    const int originalColumn = original.positionInBlock();
    const QPair<int, int> blocks = selectedBlockNumbers();

    int nonEmptyLines = 0;
    int commentedLines = 0;
    for (int blockNumber = blocks.first; blockNumber <= blocks.second; ++blockNumber) {
        const QTextBlock block = document()->findBlockByNumber(blockNumber);
        if (!block.isValid() || block.text().trimmed().isEmpty()) {
            continue;
        }

        ++nonEmptyLines;
        const int column = firstNonWhitespaceColumn(block.text());
        if (block.text().mid(column).startsWith(prefix)) {
            ++commentedLines;
        }
    }

    const bool uncomment = nonEmptyLines > 0 && commentedLines == nonEmptyLines;
    int cursorDelta = 0;

    QTextCursor edit(document());
    edit.beginEditBlock();
    for (int blockNumber = blocks.first; blockNumber <= blocks.second; ++blockNumber) {
        const QTextBlock block = document()->findBlockByNumber(blockNumber);
        if (!block.isValid() || block.text().trimmed().isEmpty()) {
            continue;
        }

        const QString text = block.text();
        const int column = firstNonWhitespaceColumn(text);
        edit.setPosition(block.position() + column);

        if (!uncomment) {
            const QString insertion = prefix + " ";
            edit.insertText(insertion);
            if (blockNumber == originalBlockNumber && originalColumn >= column) {
                cursorDelta += insertion.length();
            }
            continue;
        }

        int removeLength = prefix.length();
        if (text.mid(column + prefix.length()).startsWith(' ')) {
            ++removeLength;
        }

        edit.setPosition(block.position() + column + removeLength, QTextCursor::KeepAnchor);
        edit.removeSelectedText();
        if (blockNumber == originalBlockNumber) {
            if (originalColumn >= column + removeLength) {
                cursorDelta -= removeLength;
            } else if (originalColumn >= column) {
                cursorDelta += column - originalColumn;
            }
        }
    }
    edit.endEditBlock();

    if (hadSelection) {
        const QTextBlock firstBlock = document()->findBlockByNumber(blocks.first);
        const QTextBlock lastBlock = document()->findBlockByNumber(blocks.second);
        if (firstBlock.isValid() && lastBlock.isValid()) {
            QTextCursor selection(firstBlock);
            selection.setPosition(firstBlock.position());
            selection.setPosition(qMax(firstBlock.position(), lastBlock.position() + lastBlock.length() - 1),
                                  QTextCursor::KeepAnchor);
            setTextCursor(selection);
        }
        return;
    }

    const QTextBlock currentBlock = document()->findBlockByNumber(originalBlockNumber);
    if (currentBlock.isValid()) {
        QTextCursor restored(currentBlock);
        restored.setPosition(currentBlock.position() + qMax(0, originalColumn + cursorDelta));
        setTextCursor(restored);
    }
}

QString CodeEditor::currentLineIndent() const
{
    const QString blockText = textCursor().block().text();
    QString indent;
    for (const QChar ch : blockText) {
        if (ch == ' ' || ch == '\t') {
            indent.append(ch);
        } else {
            break;
        }
    }
    return indent;
}

QPair<int, int> CodeEditor::selectedBlockNumbers() const
{
    const QTextCursor cursor = textCursor();
    int start = qMin(cursor.anchor(), cursor.position());
    int end = qMax(cursor.anchor(), cursor.position());

    if (cursor.hasSelection() && end > start) {
        QTextCursor endCursor(document());
        endCursor.setPosition(end);
        if (endCursor.positionInBlock() == 0) {
            --end;
        }
    }

    end = qBound(0, end, document()->characterCount() - 1);
    const QTextBlock firstBlock = document()->findBlock(start);
    const QTextBlock lastBlock = document()->findBlock(end);
    return {firstBlock.blockNumber(), lastBlock.blockNumber()};
}

QString CodeEditor::textBetween(int start, int end) const
{
    QTextCursor cursor(document());
    cursor.setPosition(qBound(0, start, document()->characterCount() - 1));
    cursor.setPosition(qBound(0, end, document()->characterCount() - 1), QTextCursor::KeepAnchor);
    QString text = cursor.selectedText();
    text.replace(QChar::ParagraphSeparator, '\n');
    return text;
}

int CodeEditor::blockEndPosition(int blockNumber) const
{
    const QTextBlock block = document()->findBlockByNumber(blockNumber);
    if (!block.isValid()) {
        return document()->characterCount() - 1;
    }

    return qMin(block.position() + block.length(), document()->characterCount() - 1);
}

void CodeEditor::selectBlockRange(int firstBlockNumber, int lastBlockNumber)
{
    const QTextBlock firstBlock = document()->findBlockByNumber(qBound(0, firstBlockNumber, blockCount() - 1));
    const QTextBlock lastBlock = document()->findBlockByNumber(qBound(0, lastBlockNumber, blockCount() - 1));
    if (!firstBlock.isValid() || !lastBlock.isValid()) {
        return;
    }

    QTextCursor selection(firstBlock);
    selection.setPosition(firstBlock.position());
    selection.setPosition(qMax(firstBlock.position(), blockEndPosition(lastBlock.blockNumber())),
                          QTextCursor::KeepAnchor);
    setTextCursor(selection);
}

void CodeEditor::restoreCursorToBlockColumn(int blockNumber, int column)
{
    const QTextBlock block = document()->findBlockByNumber(qBound(0, blockNumber, blockCount() - 1));
    if (!block.isValid()) {
        return;
    }

    QTextCursor cursor(block);
    cursor.setPosition(block.position() + qBound(0, column, block.text().length()));
    setTextCursor(cursor);
}

void CodeEditor::insertCompletion(const QString& completion)
{
    QTextCursor cursor = textCursor();
    const int extra = completion.length() - completer_->completionPrefix().length();
    cursor.movePosition(QTextCursor::Left);
    cursor.movePosition(QTextCursor::EndOfWord);
    cursor.insertText(completion.right(extra));
    setTextCursor(cursor);
}

QString CodeEditor::textUnderCursor() const
{
    QTextCursor cursor = textCursor();
    cursor.select(QTextCursor::WordUnderCursor);
    return cursor.selectedText();
}

void CodeEditor::refreshCompleter()
{
    QStringList words;
    if (language_ == "Python") {
        words = {
            "def", "return", "for", "while", "enumerate", "range", "len", "set", "dict", "list", "defaultdict",
            "deque", "heapq", "sorted", "append", "popleft",
        };
    } else {
        words = {
            "vector<int>", "string", "unordered_map<int, int>", "unordered_set<int>", "sort", "reverse",
            "queue<int>", "stack<int>", "priority_queue<int>", "for (int i = 0; i < n; ++i)", "for (const auto& x : xs)",
            "auto it = seen.find(x)", "if (seen.count(x))", "long long", "size_t",
        };
    }
    completer_->setModel(new QStringListModel(words, completer_));
}
