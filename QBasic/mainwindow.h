#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMap>
#include <QRegularExpression>
#include <QVariant>
#include <QInputDialog>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QStack>
#include <climits>
#include <QSet>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    bool isValidLine(const QString &input, int &lineNumber, QString &code, bool &isImmediateCmd);
    void updateCodeDisplay();
    bool parseStatement(int lineNumber, const QString &code, bool isImmediate = false);
    QVariant evaluateExpression(const QString &exp);
    bool isValidCommandSyntax(const QString &cmd);
    bool isValidREM(const QString &cmd);
    bool isValidLET(const QString &cmd);
    bool isValidPRINT(const QString &cmd);
    bool isValidINPUT(const QString &cmd);
    bool isValidGOTO(const QString &cmd);
    bool isValidIF(const QString &cmd);
    bool isValidEND(const QString &cmd);
    void executeImmediateCmd(const QString &cmd);
    void showHelp();

private:
    bool isValidVariableName(const QString &varName);
    qint32 calculateExpression(const QString &exp);
    int getOperatorPriority(QChar op);
    qint32 calculate(qint32 a, qint32 b, QChar op);
    qint32 modOperation(qint32 a, qint32 b);
    qint32 powerOperation(qint32 a, qint32 b);

    struct TreeNode {
        enum NodeType {
            NODE_PROGRAM, NODE_LET, NODE_PRINT, NODE_INPUT,
            NODE_GOTO, NODE_IF, NODE_END, NODE_REM,
            NODE_EXPRESSION, NODE_OPERATOR, NODE_VARIABLE, NODE_CONSTANT
        } type;
        QString value;
        QList<TreeNode*> children;
        int execCount;
        int trueCount;
        int falseCount;
        int lineNumber;
        int childIndex = -1;
        TreeNode* parent = nullptr;

        TreeNode(NodeType t, const QString& v, int line = -1)
            : type(t), value(v), execCount(0), trueCount(0), falseCount(0), lineNumber(line) {}
        ~TreeNode() { qDeleteAll(children); } // 递归释放子节点
    };

    TreeNode* syntaxTreeRoot;       // 语法树根节点
    QMap<QString, int> varUsageCount; // 变量使用统计
    TreeNode* currentStmtNode;      // 当前执行的语句节点

    TreeNode* parseExpression(const QString& exp); // 解析表达式为语法树
    void resetStatistics();                        // 重置统计数据
    void traverseAndPrintTree(TreeNode* node, int indent); // 遍历并打印语法树

private slots:
    void on_cmdLineEdit_editingFinished();
    void clearAll();
    void runProgram();
    void on_btnLoadCode_clicked();
    void continueProgram();

private:
    Ui::MainWindow *ui;
    QMap<int, QString> programLines;
    QMap<QString, QVariant> variables;
    bool isRunning;
    int currentLine;
    bool isInputWaiting=false;
    bool isInputMode=false;
    QString inputTargetVar;
    QSet<QString> keywords;
    bool isImmediateInput=false;
};
#endif // MAINWINDOW_H
