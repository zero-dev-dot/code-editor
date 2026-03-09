#ifndef COMPILERDIALOG_H
#define COMPILERDIALOG_H

#include <QDialog>
#include <QTextEdit>
#include <QPushButton>

class CodeEditor;

class CompilerDialog : public QDialog {
    Q_OBJECT
public:
    explicit CompilerDialog(CodeEditor *editor, QWidget *parent = nullptr);

private slots:
    void runScript();

private:
    CodeEditor *codeEditor;
    QTextEdit *outputText;
    QPushButton *runBtn;
};

#endif
