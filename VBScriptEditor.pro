QT += core gui widgets

CONFIG += c++11

TARGET = VBScriptEditor
TEMPLATE = app

SOURCES += \
    main.cpp \
    CodeEditor.cpp \
    VBScriptHighlighter.cpp \
    SearchDialog.cpp \
    SettingsDialog.cpp \
    CompilerDialog.cpp \
    QueryBuilder.cpp \
    ORMGenerator.cpp

HEADERS += \
    CodeEditor.h \
    VBScriptHighlighter.h \
    SearchDialog.h \
    SettingsDialog.h \
    CompilerDialog.h \
    QueryBuilder.h \
    ORMGenerator.h
