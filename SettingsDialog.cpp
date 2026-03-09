#include "SettingsDialog.h"
#include "CodeEditor.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QDialogButtonBox>

SettingsDialog::SettingsDialog(CodeEditor *editor, QWidget *parent)
    : QDialog(parent), codeEditor(editor) {
    
    setWindowTitle("Settings");
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    
    // Font settings
    QHBoxLayout *fontLayout = new QHBoxLayout();
    fontLayout->addWidget(new QLabel("Font:"));
    fontCombo = new QFontComboBox();
    fontCombo->setCurrentFont(editor->font());
    fontLayout->addWidget(fontCombo);
    fontLayout->addWidget(new QLabel("Size:"));
    fontSizeSpin = new QSpinBox();
    fontSizeSpin->setRange(6, 72);
    fontSizeSpin->setValue(editor->font().pointSize());
    fontLayout->addWidget(fontSizeSpin);
    mainLayout->addLayout(fontLayout);
    
    // Background color
    QHBoxLayout *bgLayout = new QHBoxLayout();
    bgLayout->addWidget(new QLabel("Background Color:"));
    bgColorBtn = new QPushButton("Choose");
    bgColor = editor->palette().color(QPalette::Base);
    connect(bgColorBtn, &QPushButton::clicked, this, &SettingsDialog::chooseBackgroundColor);
    bgLayout->addWidget(bgColorBtn);
    mainLayout->addLayout(bgLayout);
    
    // Current line color
    QHBoxLayout *currentLineLayout = new QHBoxLayout();
    currentLineLayout->addWidget(new QLabel("Current Line Color:"));
    currentLineColorBtn = new QPushButton("Choose");
    currentLineColor = QColor(Qt::yellow).lighter(160);
    connect(currentLineColorBtn, &QPushButton::clicked, this, &SettingsDialog::chooseCurrentLineColor);
    currentLineLayout->addWidget(currentLineColorBtn);
    mainLayout->addLayout(currentLineLayout);
    
    // Error line color
    QHBoxLayout *errorLineLayout = new QHBoxLayout();
    errorLineLayout->addWidget(new QLabel("Error Line Color:"));
    errorLineColorBtn = new QPushButton("Choose");
    errorLineColor = QColor(255, 200, 200);
    connect(errorLineColorBtn, &QPushButton::clicked, this, &SettingsDialog::chooseErrorLineColor);
    errorLineLayout->addWidget(errorLineColorBtn);
    mainLayout->addLayout(errorLineLayout);
    
    // Buttons
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &SettingsDialog::applySettings);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    mainLayout->addWidget(buttonBox);
}

void SettingsDialog::chooseBackgroundColor() {
    QColor color = QColorDialog::getColor(bgColor, this, "Choose Background Color");
    if (color.isValid()) {
        bgColor = color;
        bgColorBtn->setStyleSheet(QString("background-color: %1").arg(color.name()));
    }
}

void SettingsDialog::chooseCurrentLineColor() {
    QColor color = QColorDialog::getColor(currentLineColor, this, "Choose Current Line Color");
    if (color.isValid()) {
        currentLineColor = color;
        currentLineColorBtn->setStyleSheet(QString("background-color: %1").arg(color.name()));
    }
}

void SettingsDialog::chooseErrorLineColor() {
    QColor color = QColorDialog::getColor(errorLineColor, this, "Choose Error Line Color");
    if (color.isValid()) {
        errorLineColor = color;
        errorLineColorBtn->setStyleSheet(QString("background-color: %1").arg(color.name()));
    }
}

void SettingsDialog::applySettings() {
    QFont font = fontCombo->currentFont();
    font.setPointSize(fontSizeSpin->value());
    codeEditor->setFont(font);
    
    QPalette palette = codeEditor->palette();
    palette.setColor(QPalette::Base, bgColor);
    codeEditor->setPalette(palette);
    
    codeEditor->setEditorColors(currentLineColor, errorLineColor);
    
    accept();
}
