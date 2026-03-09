#include "SearchDialog.h"
#include "CodeEditor.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QTextCursor>

SearchDialog::SearchDialog(CodeEditor *editor, QWidget *parent) 
    : QWidget(parent), codeEditor(editor) {
    
    setWindowTitle("Find and Replace");
    setWindowFlags(Qt::Tool);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    
    // Search line
    QHBoxLayout *searchLayout = new QHBoxLayout();
    searchLayout->addWidget(new QLabel("Find:"));
    searchEdit = new QLineEdit();
    searchLayout->addWidget(searchEdit);
    QPushButton *nextBtn = new QPushButton("Next");
    QPushButton *prevBtn = new QPushButton("Previous");
    searchLayout->addWidget(nextBtn);
    searchLayout->addWidget(prevBtn);
    mainLayout->addLayout(searchLayout);
    
    // Replace line
    QHBoxLayout *replaceLayout = new QHBoxLayout();
    replaceLayout->addWidget(new QLabel("Replace:"));
    replaceEdit = new QLineEdit();
    replaceLayout->addWidget(replaceEdit);
    QPushButton *replaceBtn = new QPushButton("Replace");
    QPushButton *replaceAllBtn = new QPushButton("Replace All");
    replaceLayout->addWidget(replaceBtn);
    replaceLayout->addWidget(replaceAllBtn);
    mainLayout->addLayout(replaceLayout);
    
    // Options
    caseSensitiveCheck = new QCheckBox("Case Sensitive");
    mainLayout->addWidget(caseSensitiveCheck);
    wholeWordCheck = new QCheckBox("Whole Word");
    mainLayout->addWidget(wholeWordCheck);
    
    connect(nextBtn, &QPushButton::clicked, this, &SearchDialog::findNext);
    connect(prevBtn, &QPushButton::clicked, this, &SearchDialog::findPrevious);
    connect(replaceBtn, &QPushButton::clicked, this, &SearchDialog::replace);
    connect(replaceAllBtn, &QPushButton::clicked, this, &SearchDialog::replaceAll);
    connect(searchEdit, &QLineEdit::returnPressed, this, &SearchDialog::findNext);
}

void SearchDialog::findNext() {
    QString searchText = searchEdit->text();
    if (searchText.isEmpty()) return;
    
    QTextDocument::FindFlags flags;
    if (caseSensitiveCheck->isChecked())
        flags |= QTextDocument::FindCaseSensitively;
    if (wholeWordCheck->isChecked())
        flags |= QTextDocument::FindWholeWords;
    
    if (!codeEditor->find(searchText, flags)) {
        QTextCursor cursor = codeEditor->textCursor();
        cursor.movePosition(QTextCursor::Start);
        codeEditor->setTextCursor(cursor);
        codeEditor->find(searchText, flags);
    }
}

void SearchDialog::findPrevious() {
    QString searchText = searchEdit->text();
    if (searchText.isEmpty()) return;
    
    QTextDocument::FindFlags flags = QTextDocument::FindBackward;
    if (caseSensitiveCheck->isChecked())
        flags |= QTextDocument::FindCaseSensitively;
    if (wholeWordCheck->isChecked())
        flags |= QTextDocument::FindWholeWords;
    
    if (!codeEditor->find(searchText, flags)) {
        QTextCursor cursor = codeEditor->textCursor();
        cursor.movePosition(QTextCursor::End);
        codeEditor->setTextCursor(cursor);
        codeEditor->find(searchText, flags);
    }
}

void SearchDialog::replace() {
    QTextCursor cursor = codeEditor->textCursor();
    if (cursor.hasSelection() && cursor.selectedText() == searchEdit->text()) {
        cursor.insertText(replaceEdit->text());
    }
    findNext();
}

void SearchDialog::replaceAll() {
    QString searchText = searchEdit->text();
    QString replaceText = replaceEdit->text();
    if (searchText.isEmpty()) return;
    
    QTextCursor cursor = codeEditor->textCursor();
    cursor.movePosition(QTextCursor::Start);
    codeEditor->setTextCursor(cursor);
    
    QTextDocument::FindFlags flags;
    if (caseSensitiveCheck->isChecked())
        flags |= QTextDocument::FindCaseSensitively;
    if (wholeWordCheck->isChecked())
        flags |= QTextDocument::FindWholeWords;
    
    int count = 0;
    while (codeEditor->find(searchText, flags)) {
        codeEditor->textCursor().insertText(replaceText);
        count++;
    }
}
