#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>
#include <QFontComboBox>
#include <QSpinBox>
#include <QPushButton>
#include <QColorDialog>

class CodeEditor;

class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit SettingsDialog(CodeEditor *editor, QWidget *parent = nullptr);

private slots:
    void applySettings();
    void chooseBackgroundColor();
    void chooseCurrentLineColor();
    void chooseErrorLineColor();

private:
    CodeEditor *codeEditor;
    QFontComboBox *fontCombo;
    QSpinBox *fontSizeSpin;
    QPushButton *bgColorBtn;
    QPushButton *currentLineColorBtn;
    QPushButton *errorLineColorBtn;
    QColor bgColor;
    QColor currentLineColor;
    QColor errorLineColor;
};

#endif
