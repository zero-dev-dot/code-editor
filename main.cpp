#include <QApplication>
#include <QMainWindow>
#include <QCompleter>
#include <QStringListModel>
#include <QShortcut>
#include <QMenuBar>
#include <QMenu>
#include "CodeEditor.h"
#include "VBScriptHighlighter.h"
#include "SearchDialog.h"
#include "SettingsDialog.h"
#include "CompilerDialog.h"
#include "QueryBuilder.h"
#include "ORMGenerator.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    QMainWindow window;
    CodeEditor *editor = new CodeEditor(&window);
    
    // Apply VBScript syntax highlighting
    VBScriptHighlighter *highlighter = new VBScriptHighlighter(editor->document());
    
    // Setup autocompleter
    QStringList wordList = {
        "Dim", "If", "Then", "Else", "ElseIf", "End", "Sub", "Function",
        "For", "Next", "While", "Wend", "Do", "Loop", "Until", "Select",
        "Case", "Call", "Set", "Let", "Const", "Private", "Public", "Exit",
        "And", "Or", "Not", "True", "False", "Nothing", "Empty", "Null",
        "Is", "Mod", "New", "Class", "With", "Redim", "Preserve", "Erase",
        "On", "Error", "Resume", "GoTo", "Option", "Explicit", "To", "Step",
        "MsgBox", "InputBox", "WScript", "Echo", "CreateObject"
    };
    QStringListModel *model = new QStringListModel(wordList, editor);
    QCompleter *completer = new QCompleter(model, editor);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    editor->setCompleter(completer);
    
    // Sample VBScript code
    editor->setPlainText(
        "' VBScript Example\n"
        "Dim x, y\n"
        "\n"
        "Function Add(a, b)\n"
        "    Add = a + b\n"
        "End Function\n"
        "\n"
        "Sub Main()\n"
        "    x = 10\n"
        "    y = 20\n"
        "    If x > 5 Then\n"
        "        MsgBox \"x is greater than 5\"\n"
        "    End If\n"
        "    \n"
        "    For i = 1 To 10\n"
        "        WScript.Echo i\n"
        "    Next\n"
        "End Sub\n"
    );
    
    editor->updateCompleterModel();
    
    // Search dialog
    SearchDialog *searchDialog = new SearchDialog(editor, &window);
    QShortcut *searchShortcut = new QShortcut(QKeySequence("Ctrl+F"), &window);
    QObject::connect(searchShortcut, &QShortcut::activated, [searchDialog]() {
        searchDialog->show();
        searchDialog->raise();
        searchDialog->activateWindow();
    });
    
    // Settings dialog
    SettingsDialog *settingsDialog = new SettingsDialog(editor, &window);
    QMenu *editMenu = window.menuBar()->addMenu("Edit");
    QAction *settingsAction = editMenu->addAction("Settings");
    QObject::connect(settingsAction, &QAction::triggered, [settingsDialog]() {
        settingsDialog->exec();
    });
    
    // Compiler dialog
    CompilerDialog *compilerDialog = new CompilerDialog(editor, &window);
    QMenu *runMenu = window.menuBar()->addMenu("Build");
    QAction *runAction = runMenu->addAction("Compile");
    runAction->setShortcut(QKeySequence("F5"));
    QObject::connect(runAction, &QAction::triggered, [compilerDialog]() {
        compilerDialog->show();
        compilerDialog->raise();
    });
    
    // Query builder
    QueryBuilder *queryBuilder = new QueryBuilder(&window);
    QMenu *toolsMenu = window.menuBar()->addMenu("Tools");
    QAction *queryAction = toolsMenu->addAction("Query Builder");
    queryAction->setShortcut(QKeySequence("Ctrl+Q"));
    QObject::connect(queryAction, &QAction::triggered, [queryBuilder, editor]() {
        if (queryBuilder->exec() == QDialog::Accepted) {
            editor->textCursor().insertText(queryBuilder->getQuery());
        }
    });
    
    // ORM generator
    ORMGenerator *ormGenerator = new ORMGenerator(&window);
    QAction *ormAction = toolsMenu->addAction("ORM Generator");
    ormAction->setShortcut(QKeySequence("Ctrl+Shift+O"));
    QObject::connect(ormAction, &QAction::triggered, [ormGenerator, editor]() {
        if (ormGenerator->exec() == QDialog::Accepted) {
            editor->textCursor().insertText(ormGenerator->getCode());
        }
    });
    
    window.setCentralWidget(editor);
    window.resize(800, 600);
    window.setWindowTitle("VBScript Code Editor");
    window.show();
    
    return app.exec();
}
