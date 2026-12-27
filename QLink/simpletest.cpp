#include "simpletest.h"
#include <QRectF>

void SimpleTest::initTestCase() {
    ui = new MainWindow(true);
    bl.resize(6);
    QVERIFY2(bl.size() == 6, "bl 行数初始化失败！");
    for (int i = 0; i < 6; ++i) {
        bl[i].resize(8);
        for (int j = 0; j < 8; ++j) {
            bl[i][j].changeColor(0);
            bl[i][j].changeState(0);
        }
    }
}

void SimpleTest::testIsLine(){
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 8; ++j) {
            bl[i][j].changeState(0);
        }
    }
    bl[0][0].changeState(1);
    bl[0][2].changeState(1);
    QVERIFY(ui->isLine(bl,0,0,0,2) == true);
    bl[0][1].changeState(1);
    QVERIFY(ui->isLine(bl,0,0,0,2) == false);
    bl[0][2].changeState(0);
    bl[0][1].changeState(0);
    bl[2][0].changeState(1);
    QVERIFY(ui->isLine(bl,0,0,2,0) == true);
    bl[1][0].changeState(1);
    QVERIFY(ui->isLine(bl,0,0,2,0) == false);
}

void SimpleTest::testIsL(){
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 8; ++j) {
            bl[i][j].changeState(0);
        }
    }
    bl[0][0].changeState(1);
    bl[0][2].changeState(1);
    bl[2][2].changeState(1);
    bl[2][0].changeState(0);
    QVERIFY(ui->isL(bl, 0, 0, 2, 2) == true);
    bl[2][0].changeState(1);
    QVERIFY(ui->isL(bl, 0, 0, 2, 2) == false);
    bl[0][2].changeState(0);
    QVERIFY(ui->isL(bl, 0, 0, 2, 2) == true);
    bl[2][0].changeState(0);
    QVERIFY(ui->isL(bl, 0, 0, 2, 2) == true);
}

void SimpleTest::testIs2Line(){
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 8; ++j) {
            bl[i][j].changeState(0);
        }
    }
    bl[0][0].changeState(1);
    bl[5][0].changeState(1);
    QVERIFY(ui->is2Line(bl, 0, 0, 5, 0) == true);
    for(int i = 0;i < 8;++i) bl[4][i].changeState(1);
    QVERIFY(ui->is2Line(bl, 0, 0, 5, 0) == false);
    bl[4][3].changeState(0);
    QVERIFY(ui->is2Line(bl, 0, 0, 5, 0) == true);
    for(int i = 0;i < 8;++i) bl[4][i].changeState(0);
    bl[4][0].changeState(1);
    bl[5][1].changeState(1);
    QVERIFY(ui->is2Line(bl, 0, 0, 5, 0) == false);
}

void SimpleTest::testIsEliminated(){
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 8; ++j) {
            bl[i][j].changeState(0);
        }
    }
    bl[0][0].changeState(1);
    bl[0][2].changeState(1);
    QVERIFY(ui->isEliminated(bl,0,0,0,2) == true);
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 8; ++j) {
            bl[i][j].changeState(0);
        }
    }
    bl[0][0].changeState(1);
    bl[0][2].changeState(1);
    bl[2][2].changeState(1);
    bl[2][0].changeState(0);
    QVERIFY(ui->isEliminated(bl, 0, 0, 2, 2) == true);
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 8; ++j) {
            bl[i][j].changeState(0);
        }
    }
    bl[0][0].changeState(1);
    bl[5][0].changeState(1);
    QVERIFY(ui->isEliminated(bl, 0, 0, 5, 0) == true);
    for(int i = 0;i < 8;++i) bl[4][i].changeState(1);
    QVERIFY(ui->isEliminated(bl, 0, 0, 5, 0) == false);
    for(int i = 0;i < 8;++i) bl[4][i].changeState(0);
    bl[4][0].changeState(1);
    bl[5][1].changeState(1);
    QVERIFY(ui->isEliminated(bl, 0, 0, 5, 0) == false);
}

void SimpleTest::cleanupTestCase() {
    if (ui != nullptr) {
        delete ui;
        ui = nullptr;
    }
    bl.clear();
}

QTEST_MAIN(SimpleTest)
