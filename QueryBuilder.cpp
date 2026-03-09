#include "QueryBuilder.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QGroupBox>
#include <QInputDialog>

QueryBuilder::QueryBuilder(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Query Builder");
    resize(600, 500);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    
    // Table selection
    QHBoxLayout *tableLayout = new QHBoxLayout();
    tableLayout->addWidget(new QLabel("Table:"));
    tableCombo = new QComboBox();
    tableCombo->setEditable(true);
    tableLayout->addWidget(tableCombo);
    mainLayout->addLayout(tableLayout);
    
    // Columns selection
    QGroupBox *columnsGroup = new QGroupBox("Columns");
    QVBoxLayout *columnsLayout = new QVBoxLayout(columnsGroup);
    columnsList = new QListWidget();
    columnsList->setSelectionMode(QAbstractItemView::MultiSelection);
    columnsLayout->addWidget(columnsList);
    QPushButton *addColBtn = new QPushButton("Add Column");
    connect(addColBtn, &QPushButton::clicked, [this]() {
        QString col = QInputDialog::getText(this, "Add Column", "Column name:");
        if (!col.isEmpty()) columnsList->addItem(col);
    });
    columnsLayout->addWidget(addColBtn);
    mainLayout->addWidget(columnsGroup);
    
    // WHERE clause
    QGroupBox *whereGroup = new QGroupBox("WHERE Clause");
    QVBoxLayout *whereLayout = new QVBoxLayout(whereGroup);
    whereEdit = new QTextEdit();
    whereEdit->setMaximumHeight(60);
    whereLayout->addWidget(whereEdit);
    mainLayout->addWidget(whereGroup);
    
    // Query output
    QGroupBox *queryGroup = new QGroupBox("Generated Query");
    QVBoxLayout *queryLayout = new QVBoxLayout(queryGroup);
    queryEdit = new QTextEdit();
    queryEdit->setReadOnly(true);
    queryLayout->addWidget(queryEdit);
    mainLayout->addWidget(queryGroup);
    
    // Buttons
    QHBoxLayout *btnLayout = new QHBoxLayout();
    QPushButton *buildBtn = new QPushButton("Build Query");
    QPushButton *insertBtn = new QPushButton("Insert to Editor");
    QPushButton *closeBtn = new QPushButton("Close");
    connect(buildBtn, &QPushButton::clicked, this, &QueryBuilder::buildQuery);
    connect(insertBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);
    btnLayout->addWidget(buildBtn);
    btnLayout->addWidget(insertBtn);
    btnLayout->addWidget(closeBtn);
    mainLayout->addLayout(btnLayout);
    
    connect(tableCombo, &QComboBox::currentTextChanged, this, &QueryBuilder::buildQuery);
}

void QueryBuilder::buildQuery() {
    QString table = tableCombo->currentText();
    if (table.isEmpty()) {
        queryEdit->setText("");
        return;
    }
    
    QStringList cols;
    for (int i = 0; i < columnsList->count(); ++i) {
        if (columnsList->item(i)->isSelected())
            cols << columnsList->item(i)->text();
    }
    
    QString sql = "SELECT ";
    sql += cols.isEmpty() ? "*" : cols.join(", ");
    sql += " FROM " + table;
    
    QString where = whereEdit->toPlainText().trimmed();
    if (!where.isEmpty())
        sql += " WHERE " + where;
    
    query = sql;
    queryEdit->setText(sql);
}
