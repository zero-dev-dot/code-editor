#ifndef ORMGENERATOR_H
#define ORMGENERATOR_H

#include <QDialog>
#include <QTextEdit>
#include <QString>
#include <QStringList>

class ORMGenerator : public QDialog {
    Q_OBJECT
public:
    explicit ORMGenerator(QWidget *parent = nullptr);
    QString getCode() const { return code; }

private slots:
    void generateFromSchema();

private:
    QString generateModelMethods(const QString &model, const QString &table, const QStringList &fields);
    QTextEdit *schemaEdit;
    QTextEdit *codeEdit;
    QString code;
};

#endif
