#pragma once

#include <QCompleter>
#include <QPair>
#include <QPlainTextEdit>
#include <QSyntaxHighlighter>

class LineNumberArea;

class CodeEditor final : public QPlainTextEdit {
    Q_OBJECT

public:
    explicit CodeEditor(QWidget* parent = nullptr);

    void setLanguage(const QString& language);
    QString language() const;
    int lineNumberAreaWidth() const;
    void lineNumberAreaPaintEvent(QPaintEvent* event);

protected:
    void resizeEvent(QResizeEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void updateLineNumberAreaWidth(int newBlockCount);
    void highlightCurrentLine();
    void updateLineNumberArea(const QRect& rect, int dy);
    void insertCompletion(const QString& completion);

private:
    bool handleSmartBackspace();
    bool handleSmartCloser(const QString& text);
    bool handleCompletionPopupKey(QKeyEvent* event);
    bool handleSmartNewline();
    bool handleSmartOpener(const QString& text);
    void indentSelectedLines(bool indent);
    void toggleLineComment();
    QString currentLineIndent() const;
    QPair<int, int> selectedBlockNumbers() const;
    QString textUnderCursor() const;
    void refreshCompleter();

    QWidget* lineNumberArea_ = nullptr;
    QSyntaxHighlighter* highlighter_ = nullptr;
    QCompleter* completer_ = nullptr;
    QString language_ = "C++";
};
