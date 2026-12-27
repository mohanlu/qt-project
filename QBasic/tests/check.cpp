#include "mainwindow.h"
#include <QApplication>
#include <QLineEdit>
#include <QTextBrowser>
#include <iostream>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    MainWindow w;
    auto *input = w.findChild<QLineEdit*>("cmdLineEdit");
    auto *tree = w.findChild<QTextBrowser*>("treeDisplay");
    auto *output = w.findChild<QTextBrowser*>("textBrowser");
    if (!input || !tree || !output) return 2;
    auto enter = [&](const QString &line) {
        input->setText(line);
        QMetaObject::invokeMethod(&w, "on_cmdLineEdit_editingFinished", Qt::DirectConnection);
    };
    struct Example { QString expr, expected, nodes; };
    const Example examples[] = {
        {"17 MOD 5", "2", "MOD 17 5"},
        {"17MOD5", "2", "MOD 17 5"},
        {"17MOD5MOD2", "0", "MOD MOD 17 5 2"},
        {"MOD2 MOD 5", "3", "MOD MOD2 5"},
        {"X MOD Y", "2", "MOD X Y"},
        {"(X+1) MOD (Y-1)", "2", "MOD + X 1 - Y 1"},
        {"X MOD Y * 4", "8", "* MOD X Y 4"},
        {"X * 4 MOD Y", "3", "MOD * X 4 Y"},
        {"17 MOD 5 MOD 2", "0", "MOD MOD 17 5 2"},
        {"2 ** 3 ** 2 MOD 7", "1", "MOD ** 2 ** 3 2 7"},
        {"(-7) MOD 3", "2", "MOD -7 3"},
        {"MODEL mod 5", "4", "MOD MODEL 5"},
        {"(17 MOD 5)+(8 MOD 3)", "4", "+ MOD 17 5 MOD 8 3"},
        {"17 MOD (5 MOD 3)", "1", "MOD 17 MOD 5 3"}
    };
    int failures = 0;
    for (auto c : examples) {
        enter("CLEAR"); enter("10 LET X = 17"); enter("20 LET Y = 5"); enter("30 LET MODEL = 9");
        enter("35 LET MOD2 = 8"); enter("40 PRINT " + c.expr); enter("RUN");
        QString result = output->toPlainText().split('\n').first().trimmed();
        QString nodes = tree->toPlainText().simplified().section("40 PRINT 1 ",1);
        bool ok = result == c.expected && nodes == c.nodes;
        failures += !ok;
        std::cout << (ok ? "PASS " : "FAIL ") << c.expr.toStdString() << " = " << result.toStdString()
                  << "  tree: " << nodes.toStdString() << std::endl;
        if (!ok) std::cout << tree->toPlainText().toStdString() << std::endl;
    }
    enter("CLEAR"); enter("10 LET X = 20 MOD 6");
    enter("20 IF X MOD 2 = 1 THEN 40"); enter("30 PRINT X"); enter("40 END"); enter("RUN");
    const QString trace = tree->toPlainText().simplified();
    if (!trace.contains("MOD 20 6") || !trace.contains("MOD X 2 = 1 40") ||
        output->toPlainText().split('\n').first().trimmed() != "2") {
        ++failures;
        std::cout << "FAIL LET/IF: " << trace.toStdString() << std::endl;
    } else std::cout << "PASS LET/IF" << std::endl;
    return failures ? 1 : 0;
}
