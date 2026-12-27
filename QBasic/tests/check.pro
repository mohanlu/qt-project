QT += core gui widgets
CONFIG += c++17 console
CONFIG -= app_bundle
TARGET = QBasicModTests
INCLUDEPATH += ..
SOURCES += check.cpp ../mainwindow.cpp
HEADERS += ../mainwindow.h
FORMS += ../mainwindow.ui
