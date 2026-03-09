#ifndef QUERYBUILDER_H
#define QUERYBUILDER_H

#include <QDialog>
#include <QComboBox>
#include <QListWidget>
#include <QTextEdit>
#include <QPushButton>

class QueryBuilder : public QDialog {
    Q_OBJECT
public:
    explicit QueryBuilder(QWidget *parent = nullptr);
    QString getQuery() const { return query; }

private slots:
    void buildQuery();

private:
    QComboBox *tableCombo;
    QListWidget *columnsList;
    QTextEdit *whereEdit;
    QTextEdit *queryEdit;
    QString query;
};

#endif
