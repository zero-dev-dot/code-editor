#include "ORMGenerator.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QGroupBox>
#include <QSplitter>
#include <QRegExp>

ORMGenerator::ORMGenerator(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Prisma-like ORM Generator");
    resize(900, 700);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    
    QSplitter *splitter = new QSplitter(Qt::Horizontal);
    
    // Schema editor
    QWidget *schemaWidget = new QWidget();
    QVBoxLayout *schemaLayout = new QVBoxLayout(schemaWidget);
    schemaLayout->addWidget(new QLabel("Schema (Prisma-like):"));
    schemaEdit = new QTextEdit();
    schemaEdit->setPlainText(
        "model User {\n"
        "  id       Integer\n"
        "  email    String\n"
        "  name     String\n"
        "  posts    Post[]\n"
        "}\n\n"
        "model Post {\n"
        "  id        Integer\n"
        "  title     String\n"
        "  content   String\n"
        "  userId    Integer\n"
        "}"
    );
    schemaLayout->addWidget(schemaEdit);
    splitter->addWidget(schemaWidget);
    
    // Generated code
    QWidget *codeWidget = new QWidget();
    QVBoxLayout *codeLayout = new QVBoxLayout(codeWidget);
    codeLayout->addWidget(new QLabel("Generated VBScript:"));
    codeEdit = new QTextEdit();
    codeEdit->setReadOnly(true);
    codeLayout->addWidget(codeEdit);
    splitter->addWidget(codeWidget);
    
    mainLayout->addWidget(splitter);
    
    // Buttons
    QHBoxLayout *btnLayout = new QHBoxLayout();
    QPushButton *generateBtn = new QPushButton("Generate");
    QPushButton *insertBtn = new QPushButton("Insert to Editor");
    QPushButton *closeBtn = new QPushButton("Close");
    connect(generateBtn, &QPushButton::clicked, this, &ORMGenerator::generateFromSchema);
    connect(insertBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);
    btnLayout->addWidget(generateBtn);
    btnLayout->addWidget(insertBtn);
    btnLayout->addWidget(closeBtn);
    mainLayout->addLayout(btnLayout);
}

void ORMGenerator::generateFromSchema() {
    QString schema = schemaEdit->toPlainText();
    QStringList lines = schema.split('\n');
    
    QString vbCode;
    vbCode += "' Prisma-like ORM for VBScript\n\n";
    vbCode += "Class PrismaClient\n";
    vbCode += "    Private conn\n\n";
    vbCode += "    Sub Class_Initialize()\n";
    vbCode += "        Set conn = CreateObject(\"ADODB.Connection\")\n";
    vbCode += "    End Sub\n\n";
    vbCode += "    Public Sub Connect(connectionString)\n";
    vbCode += "        conn.Open connectionString\n";
    vbCode += "    End Sub\n\n";
    
    QString currentModel;
    QString tableName;
    QStringList fields;
    
    for (const QString &line : lines) {
        QString trimmed = line.trimmed();
        
        if (trimmed.startsWith("model ")) {
            if (!currentModel.isEmpty()) {
                vbCode += generateModelMethods(currentModel, tableName, fields);
                fields.clear();
            }
            currentModel = trimmed.mid(6).replace("{", "").trimmed();
            tableName = currentModel.toLower() + "s";
        } else if (!trimmed.isEmpty() && !trimmed.startsWith("}") && !currentModel.isEmpty()) {
            QStringList parts = trimmed.split(QRegExp("\\s+"));
            if (parts.size() >= 2) {
                fields << parts[0] + ":" + parts[1];
            }
        }
    }
    
    if (!currentModel.isEmpty()) {
        vbCode += generateModelMethods(currentModel, tableName, fields);
    }
    
    vbCode += "End Class\n";
    
    code = vbCode;
    codeEdit->setText(vbCode);
}

QString ORMGenerator::generateModelMethods(const QString &model, const QString &table, const QStringList &fields) {
    QString code;
    QString modelLower = model.toLower();
    
    QStringList fieldNames;
    for (const QString &field : fields) {
        QStringList parts = field.split(":");
        if (!parts[1].contains("[]")) {
            fieldNames << parts[0];
        }
    }
    
    // FindMany
    code += "    Public Function " + modelLower + "_findMany()\n";
    code += "        Dim rs, results, item\n";
    code += "        Set results = CreateObject(\"Scripting.Dictionary\")\n";
    code += "        Set rs = conn.Execute(\"SELECT * FROM " + table + "\")\n";
    code += "        Dim i: i = 0\n";
    code += "        Do While Not rs.EOF\n";
    code += "            Set item = CreateObject(\"Scripting.Dictionary\")\n";
    for (const QString &field : fieldNames) {
        code += "            item.Add \"" + field + "\", rs(\"" + field + "\")\n";
    }
    code += "            results.Add i, item\n";
    code += "            i = i + 1\n";
    code += "            rs.MoveNext\n";
    code += "        Loop\n";
    code += "        rs.Close\n";
    code += "        Set " + modelLower + "_findMany = results\n";
    code += "    End Function\n\n";
    
    // FindUnique
    code += "    Public Function " + modelLower + "_findUnique(id)\n";
    code += "        Dim rs, result\n";
    code += "        Set rs = conn.Execute(\"SELECT * FROM " + table + " WHERE " + fieldNames[0] + " = \" & id)\n";
    code += "        If Not rs.EOF Then\n";
    code += "            Set result = CreateObject(\"Scripting.Dictionary\")\n";
    for (const QString &field : fieldNames) {
        code += "            result.Add \"" + field + "\", rs(\"" + field + "\")\n";
    }
    code += "            Set " + modelLower + "_findUnique = result\n";
    code += "        Else\n";
    code += "            Set " + modelLower + "_findUnique = Nothing\n";
    code += "        End If\n";
    code += "        rs.Close\n";
    code += "    End Function\n\n";
    
    // Create
    code += "    Public Function " + modelLower + "_create(data)\n";
    code += "        Dim sql, fields, values\n";
    code += "        fields = \"";
    QStringList nonIdFields;
    for (int i = 1; i < fieldNames.size(); ++i) {
        nonIdFields << fieldNames[i];
    }
    code += nonIdFields.join(", ") + "\"\n";
    code += "        values = \"";
    for (int i = 0; i < nonIdFields.size(); ++i) {
        code += (i > 0 ? ", " : "") + QString("'\" & data(\"%1\") & \"'").arg(nonIdFields[i]);
    }
    code += "\"\n";
    code += "        sql = \"INSERT INTO " + table + " (\" & fields & \") VALUES (\" & values & \")\"\n";
    code += "        conn.Execute sql\n";
    code += "        " + modelLower + "_create = True\n";
    code += "    End Function\n\n";
    
    // Update
    code += "    Public Function " + modelLower + "_update(id, data)\n";
    code += "        Dim sql\n";
    code += "        sql = \"UPDATE " + table + " SET \"\n";
    for (int i = 1; i < fieldNames.size(); ++i) {
        code += "        sql = sql & \"" + fieldNames[i] + " = '\" & data(\"" + fieldNames[i] + "\") & \"'";
        if (i < fieldNames.size() - 1) code += ", ";
        code += "\"\n";
    }
    code += "        sql = sql & \" WHERE " + fieldNames[0] + " = \" & id\n";
    code += "        conn.Execute sql\n";
    code += "        " + modelLower + "_update = True\n";
    code += "    End Function\n\n";
    
    // Delete
    code += "    Public Function " + modelLower + "_delete(id)\n";
    code += "        conn.Execute \"DELETE FROM " + table + " WHERE " + fieldNames[0] + " = \" & id\n";
    code += "        " + modelLower + "_delete = True\n";
    code += "    End Function\n\n";
    
    return code;
}
