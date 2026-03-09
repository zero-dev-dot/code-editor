#include "CompilerDialog.h"
#include "CodeEditor.h"
#include <QVBoxLayout>
#include <QRegularExpression>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QDir>

CompilerDialog::CompilerDialog(CodeEditor *editor, QWidget *parent)
    : QDialog(parent), codeEditor(editor) {
    
    setWindowTitle("Compile VBScript");
    resize(600, 400);
    
    QVBoxLayout *layout = new QVBoxLayout(this);
    
    runBtn = new QPushButton("Compile");
    layout->addWidget(runBtn);
    
    outputText = new QTextEdit();
    outputText->setReadOnly(true);
    layout->addWidget(outputText);
    
    connect(runBtn, &QPushButton::clicked, this, &CompilerDialog::runScript);
}

void CompilerDialog::runScript() {
    outputText->clear();
    outputText->append("Compiling script...\n");
    
    QString code = codeEditor->toPlainText();
    QStringList lines = code.split('\n');
    
    int errors = 0;
    for (int i = 0; i < lines.size(); ++i) {
        QString line = lines[i].trimmed();
        if (line.isEmpty() || line.startsWith("'")) continue;
        
        // Check If without Then (but not ElseIf)
        if (line.startsWith("If", Qt::CaseInsensitive) && 
            !line.startsWith("ElseIf", Qt::CaseInsensitive) &&
            !line.contains("Then", Qt::CaseInsensitive)) {
            outputText->append(QString("Line %1: Missing 'Then' after 'If'").arg(i + 1));
            errors++;
        }
        
        // Check ElseIf without Then
        if (line.startsWith("ElseIf", Qt::CaseInsensitive) && 
            !line.contains("Then", Qt::CaseInsensitive)) {
            outputText->append(QString("Line %1: Missing 'Then' after 'ElseIf'").arg(i + 1));
            errors++;
        }
    }
    
    if (errors == 0) {
        outputText->append("\nCompilation successful!\n");
        outputText->append(QString("Total lines: %1\n").arg(lines.size()));
        
        // Generate assembly-like code
        QStringList asmCode;
        int address = 0x1000;
        
        for (const QString &line : lines) {
            QString trimmed = line.trimmed();
            QString addrStr = QString("%1").arg(address, 4, 16, QChar('0')).toUpper();
            
            if (trimmed.isEmpty()) {
                asmCode.append(QString("%1: 00          NOP").arg(addrStr));
                address += 1;
            } else if (trimmed.startsWith("'")) {
                asmCode.append(QString("%1: FF          ; %2").arg(addrStr).arg(trimmed));
                address += 1;
            } else if (trimmed.startsWith("Dim", Qt::CaseInsensitive)) {
                asmCode.append(QString("%1: 01 %2       DECL %3").arg(addrStr).arg(QString::number(trimmed.length(), 16).rightJustified(2, '0').toUpper()).arg(trimmed.mid(3).trimmed()));
                address += 2 + trimmed.length();
            } else if (trimmed.startsWith("Function", Qt::CaseInsensitive)) {
                asmCode.append(QString("%1: 10 %2       FUNC %3").arg(addrStr).arg(QString::number(trimmed.length(), 16).rightJustified(2, '0').toUpper()).arg(trimmed.mid(8).trimmed()));
                address += 2 + trimmed.length();
            } else if (trimmed.startsWith("Sub", Qt::CaseInsensitive)) {
                asmCode.append(QString("%1: 11 %2       SUB %3").arg(addrStr).arg(QString::number(trimmed.length(), 16).rightJustified(2, '0').toUpper()).arg(trimmed.mid(3).trimmed()));
                address += 2 + trimmed.length();
            } else if (trimmed.startsWith("End Function", Qt::CaseInsensitive)) {
                asmCode.append(QString("%1: 12          ENDFUNC").arg(addrStr));
                address += 1;
            } else if (trimmed.startsWith("End Sub", Qt::CaseInsensitive)) {
                asmCode.append(QString("%1: 13          ENDSUB").arg(addrStr));
                address += 1;
            } else if (trimmed.startsWith("End If", Qt::CaseInsensitive)) {
                asmCode.append(QString("%1: 24          ENDIF").arg(addrStr));
                address += 1;
            } else if (trimmed.startsWith("If", Qt::CaseInsensitive)) {
                asmCode.append(QString("%1: 20 %2       JZ %3").arg(addrStr).arg(QString::number(trimmed.length(), 16).rightJustified(2, '0').toUpper()).arg(trimmed.mid(2).trimmed()));
                address += 2 + trimmed.length();
            } else if (trimmed.startsWith("ElseIf", Qt::CaseInsensitive)) {
                asmCode.append(QString("%1: 21 %2       JZ %3").arg(addrStr).arg(QString::number(trimmed.length(), 16).rightJustified(2, '0').toUpper()).arg(trimmed.mid(6).trimmed()));
                address += 2 + trimmed.length();
            } else if (trimmed.startsWith("Else", Qt::CaseInsensitive)) {
                asmCode.append(QString("%1: 22          JMP").arg(addrStr));
                address += 1;
            } else if (trimmed.startsWith("For", Qt::CaseInsensitive)) {
                asmCode.append(QString("%1: 30 %2       LOOP %3").arg(addrStr).arg(QString::number(trimmed.length(), 16).rightJustified(2, '0').toUpper()).arg(trimmed.mid(3).trimmed()));
                address += 2 + trimmed.length();
            } else if (trimmed.startsWith("Next", Qt::CaseInsensitive)) {
                asmCode.append(QString("%1: 31          ENDLOOP").arg(addrStr));
                address += 1;
            } else if (trimmed.startsWith("While", Qt::CaseInsensitive)) {
                asmCode.append(QString("%1: 32 %2       WHILE %3").arg(addrStr).arg(QString::number(trimmed.length(), 16).rightJustified(2, '0').toUpper()).arg(trimmed.mid(5).trimmed()));
                address += 2 + trimmed.length();
            } else if (trimmed.startsWith("Wend", Qt::CaseInsensitive)) {
                asmCode.append(QString("%1: 33          WEND").arg(addrStr));
                address += 1;
            } else if (trimmed.contains("=")) {
                asmCode.append(QString("%1: 40 %2       MOV %3").arg(addrStr).arg(QString::number(trimmed.length(), 16).rightJustified(2, '0').toUpper()).arg(trimmed));
                address += 2 + trimmed.length();
            } else {
                asmCode.append(QString("%1: 50 %2       CALL %3").arg(addrStr).arg(QString::number(trimmed.length(), 16).rightJustified(2, '0').toUpper()).arg(trimmed));
                address += 2 + trimmed.length();
            }
        }
        
        // Choose output file
        QString fileName = QFileDialog::getSaveFileName(this, "Save Compiled File", "", "FRX Files (*.frx)");
        if (!fileName.isEmpty()) {
            if (!fileName.endsWith(".frx", Qt::CaseInsensitive))
                fileName += ".frx";
            
            QFile file(fileName);
            if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
                QTextStream out(&file);
                for (const QString &asmLine : asmCode) {
                    out << asmLine << "\n";
                }
                file.close();
                outputText->append(QString("Compiled file saved: %1").arg(fileName));
            } else {
                outputText->append("Error: Cannot save file");
            }
        }
    } else {
        outputText->append(QString("\nCompilation failed with %1 error(s)").arg(errors));
    }
}
