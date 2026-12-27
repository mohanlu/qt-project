#pragma once
#include <QtTest/QtTest>
#include <QObject>
#include <QVector>
#include "block.h"
#include "mainwindow.h"

class SimpleTest : public QObject
{
    Q_OBJECT

private:
    MainWindow *ui;
    QVector<QVector<Block>> bl;
private slots:
    void initTestCase();
    void testIsLine();
    void testIsL();
    void testIs2Line();
    void testIsEliminated();
    void cleanupTestCase();
};


