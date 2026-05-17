#pragma once

#include <QCompleter>
#include <QPair>
#include <QPlainTextEdit>
#include <QSyntaxHighlighter>
#include <QVector>

class LineNumberArea;

class CodeEditor final : public QPlainTextEdit {
    Q_OBJECT

public:
    explicit CodeEditor(QWidget* parent = nullptr);

    void setLanguage(const QString& language);
    QString language() const;
    void setCompilerDiagnostics(const QString& diagnosticsText);
    void clearDiagnostics();
    int diagnosticCount() const;
    QString diagnosticMessageForLine(int lineNumber) const;
    int lineNumberAreaWidth() const;
    void lineNumberAreaPaintEvent(QPaintEvent* event);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void updateLineNumberAreaWidth(int newBlockCount);
    void updateExtraSelections();
    void updateLineNumberArea(const QRect& rect, int dy);
    void insertCompletion(const QString& completion);

private:
    struct Diagnostic {
        int lineNumber = 0;
        int columnNumber = 0;
        QString severity;
        QString message;
    };

    bool handleSmartBackspace();
    bool handleSmartIndentBackspace();
    bool handleSmartAngleCloser(const QString& text);
    bool handleSmartAngleOpener(const QString& text);
    bool handleSmartBlockComment(const QString& text);
    bool handleSmartCloser(const QString& text);
    int unmatchedOpenersBeforeCursor(const QString& opener, const QString& closer) const;
    bool hasUnmatchedCloserAfterCursor(const QString& opener, const QString& closer) const;
    int consecutiveClosersFromCursor(const QString& closer) const;
    bool handleCompletionPopupKey(QKeyEvent* event);
    bool handleLineActionShortcut(QKeyEvent* event);
    bool handleSmartNewline();
    bool handleSmartOpener(const QString& text);
    void indentSelectedLines(bool indent);
    void moveSelectedLines(bool down);
    void copySelectedLines(bool down);
    void deleteSelectedLines();
    void selectCurrentLine();
    void toggleLineComment();
    QString currentLineIndent() const;
    QPair<int, int> selectedBlockNumbers() const;
    QString textBetween(int start, int end) const;
    int blockEndPosition(int blockNumber) const;
    void selectBlockRange(int firstBlockNumber, int lastBlockNumber);
    void restoreCursorToBlockColumn(int blockNumber, int column);
    QString textUnderCursor() const;
    void refreshCompleter();

    QWidget* lineNumberArea_ = nullptr;
    QSyntaxHighlighter* highlighter_ = nullptr;
    QCompleter* completer_ = nullptr;
    QVector<Diagnostic> diagnostics_;
    QString language_ = "C++";
};
