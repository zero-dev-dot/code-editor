#ifndef CODEEDITOR_H
#define CODEEDITOR_H

#include <QPlainTextEdit>
#include <QObject>
#include <QCompleter>
#include <QPropertyAnimation>

class LineNumberArea;

class CodeEditor : public QPlainTextEdit {
    Q_OBJECT
    Q_PROPERTY(qreal foldButtonOpacity READ getFoldButtonOpacity WRITE setFoldButtonOpacity)
public:
    explicit CodeEditor(QWidget *parent = nullptr);
    void lineNumberAreaPaintEvent(QPaintEvent *event);
    int lineNumberAreaWidth();
    void toggleBreakpoint(int line);
    bool hasBreakpoint(int line) const;
    void toggleFold(int line);
    bool isFolded(int line) const;
    void setCompleter(QCompleter *c);
    QCompleter *completer() const;
    void updateCompleterModel();
    void checkDuplicates();
    void setEditorColors(const QColor &currentLine, const QColor &errorLine);
    qreal getFoldButtonOpacity() const { return foldButtonOpacity; }
    void setFoldButtonOpacity(qreal opacity) { foldButtonOpacity = opacity; lineNumberArea->update(); }

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *e) override;
    void focusInEvent(QFocusEvent *e) override;
    bool event(QEvent *event) override;
    void paintEvent(QPaintEvent *e) override;

private slots:
    void updateLineNumberAreaWidth(int newBlockCount);
    void highlightCurrentLine();
    void updateLineNumberArea(const QRect &rect, int dy);
    void insertCompletion(const QString &completion);
    void checkSyntax();

private:
    QString textUnderCursor() const;
    QWidget *lineNumberArea;
    QSet<int> breakpoints;
    QSet<int> foldedBlocks;
    QCompleter *c;
    QStringList baseWords;
    QMap<int, QString> errorMessages;
    QColor currentLineColor;
    QColor errorLineColor;
    int hoverLine;
    bool isHoveringLineArea;
    qreal foldButtonOpacity;
    QPropertyAnimation *fadeAnimation;
    
    friend class LineNumberArea;
};

class LineNumberArea : public QWidget {
public:
    LineNumberArea(CodeEditor *editor) : QWidget(editor), codeEditor(editor) {}
    QSize sizeHint() const override { return QSize(codeEditor->lineNumberAreaWidth(), 0); }

protected:
    void paintEvent(QPaintEvent *event) override { codeEditor->lineNumberAreaPaintEvent(event); }
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    CodeEditor *codeEditor;
};

#endif
