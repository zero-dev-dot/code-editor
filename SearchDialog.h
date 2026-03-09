#ifndef SEARCHDIALOG_H
#define SEARCHDIALOG_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>

class CodeEditor;

class SearchDialog : public QWidget {
    Q_OBJECT
public:
    explicit SearchDialog(CodeEditor *editor, QWidget *parent = nullptr);

private slots:
    void findNext();
    void findPrevious();
    void replace();
    void replaceAll();

private:
    CodeEditor *codeEditor;
    QLineEdit *searchEdit;
    QLineEdit *replaceEdit;
    QCheckBox *caseSensitiveCheck;
    QCheckBox *wholeWordCheck;
};

#endif
