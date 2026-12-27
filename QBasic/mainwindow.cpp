
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QRegularExpression>
#include <climits>
#include <QTimer>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , syntaxTreeRoot(nullptr)
    , currentStmtNode(nullptr)
    , ui(new Ui::MainWindow)
    , isRunning(false)
    , currentLine(-1)
    , isInputWaiting(false)
    , isInputMode(false)
    , isImmediateInput(false)
{
    ui->setupUi(this);
    connect(ui->btnClearCode, &QPushButton::clicked, this, &MainWindow::clearAll);
    connect(ui->btnRunCode, &QPushButton::clicked, this, &MainWindow::runProgram);
    connect(ui->btnLoadCode, &QPushButton::clicked, this, &MainWindow::on_btnLoadCode_clicked);
    connect(ui->cmdLineEdit, &QLineEdit::editingFinished, this, &MainWindow::on_cmdLineEdit_editingFinished);


    // 初始化BASIC关键字
    keywords.insert("LET");
    keywords.insert("PRINT");
    keywords.insert("INPUT");
    keywords.insert("GOTO");
    keywords.insert("IF");
    keywords.insert("THEN");
    keywords.insert("END");
    keywords.insert("REM");
    keywords.insert("MOD");
}

MainWindow::~MainWindow()
{
    delete syntaxTreeRoot;
    delete ui;
}

// ========== 变量名合法性校验 ==========
bool MainWindow::isValidVariableName(const QString &varName)
{
    if (varName.isEmpty() || varName[0].isDigit()) {
        return false;
    }
    QRegularExpression varPattern("^[A-Za-z_][A-Za-z0-9_]*$");
    if (!varPattern.match(varName).hasMatch()) {
        return false;
    }
    if (keywords.contains(varName.toUpper())) {
        return false;
    }
    return true;
}

// ========== 指令语法校验 ==========
bool MainWindow::isValidREM(const QString &cmd)
{
    QRegularExpression pattern("^REM\\s+.+$");
    return pattern.match(cmd).hasMatch();
}

bool MainWindow::isValidLET(const QString &cmd)
{
    QRegularExpression pattern(
        "^LET\\s+([A-Za-z_]\\w*)\\s*=\\s*([\\d\\w+\\-*/()\\sMOD**]+)\\s*$"
        );
    QRegularExpressionMatch match = pattern.match(cmd);
    if (!match.hasMatch()) return false;

    QString varName = match.captured(1);
    if (!isValidVariableName(varName)) {
        QMessageBox::warning(this, "变量不合法",
                             QString("变量名%1不合法").arg(varName));
        return false;
    }
    return true;
}

bool MainWindow::isValidPRINT(const QString &cmd)
{
    QRegularExpression pattern(
        "^PRINT\\s+([\\d\\w+\\-*/()\\sMOD**]+)\\s*$"
        );
    return pattern.match(cmd).hasMatch();
}

bool MainWindow::isValidINPUT(const QString &cmd)
{
    QRegularExpression pattern(
        "^INPUT\\s+([A-Za-z_]\\w*)\\s*$"
        );
    QRegularExpressionMatch match = pattern.match(cmd);
    if (!match.hasMatch()) return false;

    QString varName = match.captured(1);
    if (!isValidVariableName(varName)) {
        QMessageBox::warning(this, "变量不合法",
                             QString("变量名%1不合法").arg(varName));
        return false;
    }
    return true;
}

bool MainWindow::isValidGOTO(const QString &cmd)
{
    QRegularExpression pattern("^GOTO\\s+\\d{1,6}\\s*$");
    bool ok;
    if (pattern.match(cmd).hasMatch()) {
        int line = cmd.split(" ", Qt::SkipEmptyParts)[1].toInt(&ok);
        return ok && line <= 1000000 && line > 0;
    }
    return false;
}

bool MainWindow::isValidIF(const QString &cmd)
{
    QRegularExpression pattern(
        "^IF\\s+([\\d\\w+\\-*/()\\sMOD**]+?)\\s*([=<>])\\s*([\\d\\w+\\-*/()\\sMOD**]+?)\\s+THEN\\s+(\\d+)\\s*$",
        QRegularExpression::CaseInsensitiveOption
        );
    QRegularExpressionMatch match = pattern.match(cmd);
    if (!match.hasMatch()) return false;

    // 提取行号并校验范围（1-1000000）
    bool ok;
    int line = match.captured(4).toInt(&ok);
    return ok && line > 0 && line <= 1000000;
}

bool MainWindow::isValidEND(const QString &cmd)
{
    QRegularExpression pattern("^END\\s*$");
    return pattern.match(cmd).hasMatch();
}

bool MainWindow::isValidCommandSyntax(const QString &cmd)
{
    if (cmd.isEmpty()) return true;
    return isValidREM(cmd) || isValidLET(cmd) || isValidPRINT(cmd) ||
           isValidINPUT(cmd) || isValidGOTO(cmd) || isValidIF(cmd) || isValidEND(cmd);
}

// ========== 行解析 ==========
bool MainWindow::isValidLine(const QString &input, int &lineNumber, QString &code, bool &isImmediateCmd)
{
    isImmediateCmd = false;
    QString trimmedInput = input.trimmed();
    if (trimmedInput.isEmpty()) return true;

    bool isOnlyNumber = false;
    trimmedInput.toInt(&isOnlyNumber);
    if (isOnlyNumber) {
        lineNumber = trimmedInput.toInt();
        code = "";
        return true;
    }

    QString cmdUpper = trimmedInput.toUpper();
    QString originalInput = trimmedInput;

    if (!isInputMode) {
        QRegularExpression immediatePattern("^(LET|PRINT|INPUT)\\s.+$", QRegularExpression::CaseInsensitiveOption);
        QRegularExpressionMatch immediateMatch = immediatePattern.match(originalInput);
        if (immediateMatch.hasMatch()) {
            QString cmdKeyword = immediateMatch.captured(1).toUpper();
            if (cmdKeyword != immediateMatch.captured(1)) {
                QMessageBox::warning(this, "指令不合法", "无有效指令");
                return false;
            }
            isImmediateCmd = true;
            code = originalInput;
            return isValidCommandSyntax(cmdUpper);
        }

        QRegularExpression linePattern("^\\s*(\\d+)\\s+(.*)$");
        QRegularExpressionMatch lineMatch = linePattern.match(originalInput);
        if (!lineMatch.hasMatch()) {
            QMessageBox::warning(this, "指令不合法", "指令格式错误");
            return false;
        }

        bool conversionOk;
        lineNumber = lineMatch.captured(1).toInt(&conversionOk);
        if (!conversionOk || lineNumber <= 0 || lineNumber > 1000000) {
            QMessageBox::warning(this, "指令不合法", "行号错误");
            return false;
        }

        code = lineMatch.captured(2).trimmed();
        if (code.isEmpty()) return true;

        QString codeUpper = code.toUpper();
        if (!isValidCommandSyntax(codeUpper)) {
            QRegularExpression keywordPattern("^(LET|PRINT|INPUT|GOTO|IF|END|REM)", QRegularExpression::CaseInsensitiveOption);
            QRegularExpressionMatch keywordMatch = keywordPattern.match(code);
            if (keywordMatch.hasMatch() && keywordMatch.captured(1).toUpper() != keywordMatch.captured(1)) {
                QMessageBox::warning(this, "指令不合法", "无有效指令");
            }
            else if (keywordMatch.hasMatch() && keywordMatch.captured(1).toUpper() == "IF") {
                QMessageBox::warning(this, "指令不合法", "IF语句格式错误");
            }
            else {
                QMessageBox::warning(this, "指令不合法", "表达式格式错误");
            }
            return false;
        }
    }

    return true;
}

void MainWindow::updateCodeDisplay()
{
    ui->CodeDisplay->clear();
    for (auto it = programLines.begin(); it != programLines.end(); ++it) {
        ui->CodeDisplay->append(QString("%1 %2").arg(it.key()).arg(it.value()));
    }
}

void MainWindow::executeImmediateCmd(const QString &cmd)
{
    isImmediateInput = (cmd.startsWith("INPUT"));
    TreeNode* tempRoot = syntaxTreeRoot;
    syntaxTreeRoot = nullptr;
    parseStatement(-1, cmd, true);
    syntaxTreeRoot = tempRoot;
}

//继续执行程序
void MainWindow::continueProgram()
{
    if (!isRunning || isInputWaiting){
        if(!isRunning) {
            ui->textBrowser->append("程序执行完毕");
            traverseAndPrintTree(syntaxTreeRoot,0);
        }
        return;
    }


    if (programLines.contains(currentLine)) {
        QString code = programLines[currentLine];
        parseStatement(currentLine, code); // 执行当前行

        if (!isInputWaiting) {
            auto it = programLines.find(currentLine);
            ++it;
            currentLine = (it != programLines.end()) ? it.key() : -1;

            // 如果还有下一行，继续执行
            if (currentLine != -1) {
                continueProgram();
            } else {
                isRunning = false;
                ui->textBrowser->append("程序执行完毕");
                traverseAndPrintTree(syntaxTreeRoot,0);
            }
        }
    } else {
        isRunning = false;
        ui->textBrowser->append("程序执行完毕");
        traverseAndPrintTree(syntaxTreeRoot,0);
    }
    if(!isInputMode) ui->cmdLineEdit->clear();
}

//输入处理
void MainWindow::on_cmdLineEdit_editingFinished()
{
    QString input = ui->cmdLineEdit->text().trimmed();
    if (input.isEmpty()) {

        ui->cmdLineEdit->clear();
        return;
    }


    if (isInputMode && isInputWaiting)
    {
        bool isNum;
        qint32 num = input.toInt(&isNum);


        if (isNum)
        {
            // 给目标变量赋值
            variables[inputTargetVar] = QVariant(num);
            QString allText = ui->textBrowser->toPlainText();
            QStringList lines = allText.split("\n", Qt::SkipEmptyParts);
            if (!lines.isEmpty() && lines.last() == "?") {
                lines.removeLast();
                lines.append(QString("? %1").arg(num));
                ui->textBrowser->setText(lines.join("\n"));
            } else {
                ui->textBrowser->append(QString("? %1").arg(num));
            }


            isInputMode = false;
            isInputWaiting = false;
            inputTargetVar.clear();
        }

        else
        {
            ui->textBrowser->append("错误：仅支持整数输入，请重新输入！");
            ui->textBrowser->append("?"); // 重新显示输入提示符
            ui->cmdLineEdit->clear();
            return;
        }



        if (isImmediateInput)
        {
            isImmediateInput = false;
            ui->cmdLineEdit->clear();
            return;
        }
        else
        {
            auto it = programLines.find(currentLine);
            if (it != programLines.end()) ++it;
            currentLine = (it != programLines.end()) ? it.key() : -1;
            continueProgram();
        }
        ui->cmdLineEdit->clear();
        return;
    }
    ui->cmdLineEdit->clear();

    QString cmd = input;
    if (cmd == "RUN") {
        runProgram();
        return;
    } else if (cmd == "LOAD") {
        on_btnLoadCode_clicked();
        return;
    } else if (cmd == "CLEAR") {
        clearAll();
        return;
    } else if (cmd == "HELP") {
        showHelp();
        return;
    } else if (cmd == "QUIT") {
        close();
        return;
    }



    int lineNumber;
    QString code;
    bool isImmediateCmd;

    if (isValidLine(input, lineNumber, code, isImmediateCmd)) {
        if (isImmediateCmd) {
            executeImmediateCmd(code);
        } else {
            if (code.isEmpty()) {
                if(programLines.contains(lineNumber)) programLines.remove(lineNumber);
            } else {
                programLines[lineNumber] = code;
            }
            updateCodeDisplay();
        }
    }
}

void MainWindow::on_btnLoadCode_clicked()
{
    if(isInputMode) return;
    disconnect(ui->btnLoadCode, &QPushButton::clicked, this, &MainWindow::on_btnLoadCode_clicked);
    QString filePath = QFileDialog::getOpenFileName(
        this, "加载程序", "", "TXT文件 (*.txt);;所有文件 (*.*)"
        );
    if (filePath.isEmpty()) return;

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "错误", "无法打开文件：" + file.errorString());
        return;
    }

    programLines.clear();
    QTextStream in(&file);
    int lineCount = 0;

    while (!in.atEnd()) {
        lineCount++;
        QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith("'")) continue;

        QRegularExpression keywordPattern("^(\\d+\\s*)?(LET|PRINT|INPUT|GOTO|IF|END|REM)", QRegularExpression::CaseInsensitiveOption);
        QRegularExpressionMatch keywordMatch = keywordPattern.match(line);
        if (keywordMatch.hasMatch()) {
            QString keyword = keywordMatch.captured(2);
            if (keyword.toUpper() != keyword) {
                QMessageBox::warning(this, "加载警告",
                                    QString("已跳过").arg(lineCount).arg(keyword));
                continue;
            }
        }

        int lineNum;
        QString code;
        bool isImmediate;
        if (isValidLine(line, lineNum, code, isImmediate)) {
            if (!isImmediate && !code.isEmpty()) {
                programLines[lineNum] = code;
            }
        } else {
            QMessageBox::warning(this, "加载警告",
                                 QString("第%1行格式错误，已跳过").arg(lineCount));
        }
    }

    file.close();
    updateCodeDisplay();
    connect(ui->btnLoadCode, &QPushButton::clicked, this, &MainWindow::on_btnLoadCode_clicked);
}

// ========== 程序运行（初始化） ==========
void MainWindow::runProgram()
{
    if (programLines.isEmpty()) {
        QMessageBox::information(this, "提示", "程序为空，无法运行");
        return;
    }
    // 重置状态
    variables.clear();
    isRunning = true;
    isInputWaiting = false;
    isInputMode = false;
    isImmediateInput = false;
    inputTargetVar.clear();
    currentLine = programLines.firstKey();
    ui->textBrowser->clear();
    ui->cmdLineEdit->clear();
    ui->treeDisplay->clear();

    if (syntaxTreeRoot) {
        delete syntaxTreeRoot; // 递归释放所有节点
        syntaxTreeRoot = nullptr;
    }
    varUsageCount.clear(); // 清空变量使用统计
    currentStmtNode = nullptr; // 重置当前语句节点

    syntaxTreeRoot = new TreeNode(TreeNode::NODE_PROGRAM, "PROGRAM");
    resetStatistics();

    if (currentLine == -1) {
        isRunning = false;
        ui->textBrowser->append("错误：找不到起始行");
        return;
    }

    continueProgram();

}


// ========== 运算符优先级 ==========
int MainWindow::getOperatorPriority(QChar op)
{
    if (op == '^') return 3;
    if (op == '*' || op == '/' || op == '%') return 2;
    if (op == '+' || op == '-') return 1;
    return 0;
}

qint32 MainWindow::modOperation(qint32 a, qint32 b)
{
    if (b == 0) {
        ui->textBrowser->append("错误：MOD运算除数不能为0");
        isRunning = false;
        return INT_MIN;
    }
    qint32 remainder = a % b;
    if ((remainder > 0 && b < 0) || (remainder < 0 && b > 0)) {
        remainder += b;
    }
    return remainder;
}

qint32 MainWindow::powerOperation(qint32 a, qint32 b)
{
    if (b < 0) {
        ui->textBrowser->append("错误：幂运算不支持负指数");
        isRunning = false;
        return INT_MIN;
    }
    qint64 result = 1;
    for (int i = 0; i < b; i++) {
        result *= a;
        if (result > INT_MAX || result < INT_MIN) {
            ui->textBrowser->append("错误：幂运算结果超出32位整数范围");
            isRunning = false;
            return INT_MIN;
        }
    }
    return static_cast<qint32>(result);
}

qint32 MainWindow::calculate(qint32 a, qint32 b, QChar op)
{
    switch (op.toLatin1()) {
    case '+': return a + b;
    case '-': return a - b;
    case '*': return a * b;
    case '/':
        if (b == 0) {
            ui->textBrowser->append("错误：除数不能为0");
            isRunning = false;
            return INT_MIN;
        }
        return a / b;
    case '%': return modOperation(a, b);
    case '^': return powerOperation(a, b);
    default:
        ui->textBrowser->append("错误：运算符错误");
        isRunning = false;
        return INT_MIN;
    }
}

// 先识别完整的关键字，再去掉空白，避免把 MODEL 等变量名拆开。
static QString normalizeExpression(QString text)
{
    static const QRegularExpression tokens(
        R"((?<=[0-9)])MOD(?=[0-9])|[A-Za-z_]\w*|\d+|\*\*|\S)",
        QRegularExpression::CaseInsensitiveOption);
    auto it = tokens.globalMatch(text);
    QString result;
    while (it.hasNext()) {
        const QString token = it.next().captured();
        if (token.compare("MOD", Qt::CaseInsensitive) == 0) {
            result += '%';
        } else if (token == "**") {
            result += '^';
        } else if (!result.isEmpty() && (result.back().isDigit() || result.back() == ')')
                   && token.startsWith("MOD", Qt::CaseInsensitive) && token.size() > 3
                   && token[3].isDigit()) {
            // 紧凑写法 17MOD5 或 (X+1)MOD2，保留以 MOD 开头的变量名。
            result += '%' + token.mid(3);
        } else {
            result += token;
        }
    }
    return result;
}

qint32 MainWindow::calculateExpression(const QString &exp)
{
    const QString cleanExp = normalizeExpression(exp);

    QRegularExpression illegalOpPattern("[^\\d\\w+\\-*/()%^]");
    if (illegalOpPattern.match(cleanExp).hasMatch()) {
        ui->textBrowser->append("错误：运算符错误");
        isRunning = false;
        return INT_MIN;
    }

    QRegularExpression illegalNegativePattern("([+\\-*/%^])-\\d");
    if (illegalNegativePattern.match(cleanExp).hasMatch()) {
        ui->textBrowser->append("错误：表达式格式错误");
        isRunning = false;
        return INT_MIN;
    }

    QStack<qint32> numStack;
    QStack<QChar> opStack;
    int i = 0;

    while (i < cleanExp.length()) {
        QChar c = cleanExp[i];

        if (c.isDigit() || (c == '-' && (i == 0 || cleanExp[i-1] == '(' || cleanExp[i-1] == '+' ||
                                         cleanExp[i-1] == '-' || cleanExp[i-1] == '*' || cleanExp[i-1] == '/' ||
                                         cleanExp[i-1] == '%' || cleanExp[i-1] == '^'))) {
            bool isNegative = (c == '-' && (i == 0 || cleanExp[i-1] == '('));
            if (isNegative) i++;
            qint32 num = 0;
            while (i < cleanExp.length() && cleanExp[i].isDigit()) {
                num = num * 10 + (cleanExp[i].digitValue());
                if (num > INT_MAX / 10 || (num == INT_MAX / 10 && cleanExp[i].digitValue() > INT_MAX % 10)) {
                    ui->textBrowser->append("错误：数字超出32位整数范围");
                    isRunning = false;
                    return INT_MIN;
                }
                i++;
            }
            if (isNegative) num = -num;
            numStack.push(num);
        }
        else if (c.isLetter() || c == '_') {
            QString varName;
            while (i < cleanExp.length() && (cleanExp[i].isLetterOrNumber() || cleanExp[i] == '_')) {
                varName += cleanExp[i];
                i++;
            }
            if (!isValidVariableName(varName)) {
                ui->textBrowser->append(QString("错误：变量名%1不合法").arg(varName));
                isRunning = false;
                return INT_MIN;
            }
            if (variables.contains(varName)) {
                bool ok;
                qint32 varVal = variables[varName].toInt(&ok);
                if (!ok) {
                    ui->textBrowser->append(QString("错误：变量%1非整数").arg(varName));
                    isRunning = false;
                    return INT_MIN;
                }
                numStack.push(varVal);
            } else {
                ui->textBrowser->append(QString("错误：未定义变量%1").arg(varName));
                isRunning = false;
                return INT_MIN;
            }
            varUsageCount[varName]++;
        }
        else if (c == '(') {
            opStack.push(c);
            i++;
        } else if (c == ')') {
            while (!opStack.isEmpty() && opStack.top() != '(') {
                if (numStack.size() < 2) {
                    ui->textBrowser->append("错误：表达式格式错误");
                    isRunning = false;
                    return INT_MIN;
                }
                qint32 b = numStack.pop();
                qint32 a = numStack.pop();
                QChar op = opStack.pop();
                numStack.push(calculate(a, b, op));
            }
            if (opStack.isEmpty()) {
                ui->textBrowser->append("错误：括号不匹配");
                isRunning = false;
                return INT_MIN;
            }
            opStack.pop();
            i++;
        }
        else if (c == '+' || c == '-' || c == '*' || c == '/' || c == '%' || c == '^') {
            while (!opStack.isEmpty() && opStack.top() != '(' &&
                   ((c != '^' && getOperatorPriority(opStack.top()) >= getOperatorPriority(c)) ||
                    (c == '^' && getOperatorPriority(opStack.top()) > getOperatorPriority(c)))) {
                if (numStack.size() < 2) {
                    ui->textBrowser->append("错误：表达式格式错误");
                    return INT_MIN;
                }
                qint32 b = numStack.pop();
                qint32 a = numStack.pop();
                QChar op = opStack.pop();
                numStack.push(calculate(a, b, op));
            }
            opStack.push(c);
            i++;
        }
        else {
            ui->textBrowser->append(QString("错误：非法运算符%1").arg(c));
            isRunning = false;
            return INT_MIN;
        }
    }

    while (!opStack.isEmpty()) {
        if (opStack.top() == '(') {
            ui->textBrowser->append("错误：括号不匹配");
            isRunning = false;
            return INT_MIN;
        }
        if (numStack.size() < 2) {
            ui->textBrowser->append("错误：表达式格式错误");
            isRunning = false;
            return INT_MIN;
        }
        qint32 b = numStack.pop();
        qint32 a = numStack.pop();
        QChar op = opStack.pop();
        numStack.push(calculate(a, b, op));
    }

    if (numStack.size() != 1) {
        ui->textBrowser->append("错误：表达式格式错误");
        isRunning = false;
        return INT_MIN;
    }

    return numStack.top();
}

QVariant MainWindow::evaluateExpression(const QString &exp)
{
    QString trimmedExp = exp.trimmed();
    if (trimmedExp.isEmpty()) return QVariant();

    qint32 result = calculateExpression(trimmedExp);

    QRegularExpression varPattern("^[A-Za-z_][A-Za-z0-9_]*$");
    if (varPattern.match(trimmedExp).hasMatch() && variables.contains(trimmedExp)) {
        return variables[trimmedExp];
    }

    return QVariant(result);
}


bool MainWindow::parseStatement(int lineNumber, const QString &code, bool isImmediate)
{
    QString trimmedCode = code.trimmed();
    QString codeUpper = trimmedCode.toUpper();
    currentStmtNode = nullptr;

    if (!isImmediate && syntaxTreeRoot) {
        for (auto node : syntaxTreeRoot->children) {
            if (node->lineNumber == lineNumber) {
                currentStmtNode = node;
                break;
            }
        }
    }
    if(currentStmtNode == nullptr){
    if (codeUpper.startsWith("REM")) {
        currentStmtNode = new TreeNode(TreeNode::NODE_REM, trimmedCode, lineNumber);
    }
    else if (codeUpper.startsWith("LET")) {
        QRegularExpression letPattern("^LET\\s+([A-Za-z_]\\w*)\\s*=\\s*(.*)$", QRegularExpression::CaseInsensitiveOption);
        QRegularExpressionMatch match = letPattern.match(trimmedCode);
        if (match.hasMatch()) {
            QString var = match.captured(1);
            QString exp = match.captured(2);
            currentStmtNode = new TreeNode(TreeNode::NODE_LET, "LET =", lineNumber);
            TreeNode* varNode = new TreeNode(TreeNode::NODE_VARIABLE, var);
            varNode->parent = currentStmtNode;
            varNode->childIndex = 0;
            currentStmtNode->children.append(varNode);
            TreeNode* expNode = parseExpression(exp);
            expNode->parent = currentStmtNode;
            expNode->childIndex = 1;
            currentStmtNode->children.append(expNode);
        }
    }
    else if (codeUpper.startsWith("PRINT")) {
        QRegularExpression printPattern("^PRINT\\s+(.*)$", QRegularExpression::CaseInsensitiveOption);
        QRegularExpressionMatch match = printPattern.match(trimmedCode);
        if (match.hasMatch()) {
            currentStmtNode = new TreeNode(TreeNode::NODE_PRINT, "PRINT", lineNumber);
            TreeNode* expNode = parseExpression(match.captured(1));
            expNode->parent = currentStmtNode;
            currentStmtNode->children.append(expNode);
        }
    }
    else if (codeUpper.startsWith("INPUT")) {
        QRegularExpression inputPattern("^INPUT\\s+([A-Za-z_]\\w*)\\s*$", QRegularExpression::CaseInsensitiveOption);
        QRegularExpressionMatch match = inputPattern.match(trimmedCode);
        if (match.hasMatch()) {
            currentStmtNode = new TreeNode(TreeNode::NODE_INPUT, "INPUT", lineNumber);
            TreeNode* varNode = new TreeNode(TreeNode::NODE_VARIABLE, match.captured(1));
            varNode->parent = currentStmtNode;
            varNode->childIndex = 0;
            currentStmtNode->children.append(varNode);
        }
    }
    else if (codeUpper.startsWith("GOTO")) {
        QRegularExpression gotoPattern("^GOTO\\s+(\\d+)$", QRegularExpression::CaseInsensitiveOption);
        QRegularExpressionMatch match = gotoPattern.match(trimmedCode);
        if (match.hasMatch()) {
            currentStmtNode = new TreeNode(TreeNode::NODE_GOTO, "GOTO " + match.captured(1), lineNumber);
        }
    }
    else if (codeUpper.startsWith("IF")) {
        QRegularExpression ifPattern(
            "^IF\\s+(.*?)\\s*(=|<|>)\\s*(.*?)\\s+THEN\\s+(\\d+)$",
            QRegularExpression::CaseInsensitiveOption
            );
        QRegularExpressionMatch match = ifPattern.match(trimmedCode);
        if (match.hasMatch()) {
            QString cond = match.captured(1) + " " + match.captured(2) + " " + match.captured(3);
            QString thenLine = match.captured(4);

            currentStmtNode = new TreeNode(TreeNode::NODE_IF, "IF THEN", lineNumber);

            currentStmtNode->children.append(parseExpression(match.captured(1)));
            currentStmtNode->children.append(new TreeNode(TreeNode::NODE_OPERATOR, match.captured(2)));
            currentStmtNode->children.append(parseExpression(match.captured(3)));
            currentStmtNode->children.append(new TreeNode(TreeNode::NODE_CONSTANT, thenLine));

            for (auto child : currentStmtNode->children) {
                child->parent = currentStmtNode;
            }
        }
    }
    else if (codeUpper == "END") {
        currentStmtNode = new TreeNode(TreeNode::NODE_END, "END", lineNumber);
    }

    // 将节点添加到语法树
    if (currentStmtNode && !isImmediate) {
        if (!syntaxTreeRoot) {
            syntaxTreeRoot = new TreeNode(TreeNode::NODE_PROGRAM, "PROGRAM");
        }
        syntaxTreeRoot->children.append(currentStmtNode);
    }
    }
    // 增加当前语句执行次数
    if (currentStmtNode) {
        currentStmtNode->execCount++;
    }

    if (codeUpper.startsWith("REM")) {
        return true;
    } else if (codeUpper.startsWith("LET")) {
        QRegularExpression letPattern("^LET\\s+([A-Za-z_]\\w*)\\s*=\\s*(.*)$", QRegularExpression::CaseInsensitiveOption);
        QRegularExpressionMatch match = letPattern.match(trimmedCode);
        if (match.hasMatch()) {
            QString var = match.captured(1);
            QString exp = match.captured(2);
            qint32 val = calculateExpression(exp);
            variables[var] = QVariant(val);
        }
        return true;
    } else if (codeUpper.startsWith("PRINT")) {
        QRegularExpression printPattern("^PRINT\\s+(.*)$", QRegularExpression::CaseInsensitiveOption);
        QRegularExpressionMatch match = printPattern.match(trimmedCode);
        if (match.hasMatch()) {
            QString exp = match.captured(1);
            qint32 val = calculateExpression(exp);
            if(val != INT_MIN) ui->textBrowser->append(QString::number(val));
        }
        return true;
    } else if (codeUpper.startsWith("INPUT")) {
        QRegularExpression inputPattern("^INPUT\\s+([A-Za-z_]\\w*)\\s*$", QRegularExpression::CaseInsensitiveOption);
        QRegularExpressionMatch match = inputPattern.match(trimmedCode);
        if (match.hasMatch()) {
            inputTargetVar = match.captured(1);
            isInputMode = true;
            isInputWaiting = true;
            ui->textBrowser->append("?");
            ui->cmdLineEdit->setFocus();
            ui->cmdLineEdit->clear(); // 清空输入框，避免残留内容

            return false;
        }
        return true;
    } else if (codeUpper.startsWith("GOTO")) {
        QRegularExpression gotoPattern("^GOTO\\s+(\\d+)$", QRegularExpression::CaseInsensitiveOption);
        QRegularExpressionMatch match = gotoPattern.match(trimmedCode);
        if (match.hasMatch()) {
            int targetLine = match.captured(1).toInt();
            if (programLines.contains(targetLine)) {
                auto it = programLines.find(targetLine);
                it--;
                currentLine = it.key();
            } else {
                ui->textBrowser->append(QString("行 %1: GOTO目标行%2不存在").arg(lineNumber).arg(targetLine));
                isRunning = false;
            }
        }
        return true;
    } else if (codeUpper.startsWith("IF")) {
        QRegularExpression ifPattern(
            "^IF\\s+(.*?)\\s*(=|<|>)\\s*(.*?)\\s+THEN\\s+(\\d+)$",QRegularExpression::CaseInsensitiveOption);
        QRegularExpressionMatch match = ifPattern.match(trimmedCode);
        if (match.hasMatch()) {
            QString exp1 = match.captured(1);
            QString op = match.captured(2);
            QString exp2 = match.captured(3);
            int targetLine = match.captured(4).toInt();

            qint32 val1 = calculateExpression(exp1);
            qint32 val2 = calculateExpression(exp2);
            bool condition = false;

            if (op == "=") condition = (val1 == val2);
            else if (op == "<") condition = (val1 < val2);
            else if (op == ">") condition = (val1 > val2);

            if (condition) {
                currentStmtNode->trueCount++;
                if (programLines.contains(targetLine)) {
                    auto it = programLines.find(targetLine);
                    it--;
                    currentLine = it.key();
                }
                else {
                    ui->textBrowser->append(QString("行 %1: IF目标行%2不存在").arg(lineNumber).arg(targetLine));
                    isRunning = false;
                }
            }
            else{
                currentStmtNode->falseCount++;
            }
        }
        return true;
    } else if (codeUpper == "END") {
        isRunning = false;
        return true;
    } else {
        ui->textBrowser->append("错误：不支持的指令类型");
        return false;
    }

    return true;
}

// ========== 清空所有状态 ==========
void MainWindow::clearAll()
{
    programLines.clear();
    variables.clear();
    isRunning = false;
    isInputWaiting = false;
    isInputMode = false;
    isImmediateInput = false;
    currentLine = -1;
    inputTargetVar.clear();
    ui->CodeDisplay->clear();
    ui->textBrowser->clear();
    ui->cmdLineEdit->clear();
    ui->treeDisplay->clear();

    if (syntaxTreeRoot) {
        delete syntaxTreeRoot; // 递归释放所有节点
        syntaxTreeRoot = nullptr;
    }
    varUsageCount.clear(); // 清空变量使用统计
    currentStmtNode = nullptr; // 重置当前语句节点
}

void MainWindow::showHelp()
{
    QString helpText = "BASIC 解释器帮助信息:\n\n"
                       "支持的命令:\n"
                       "- RUN: 从最低行号开始执行程序\n"
                       "- LOAD: 加载包含程序语句的文件\n"
                       "- CLEAR: 清空当前程序和变量\n"
                       "- HELP: 显示本帮助信息\n"
                       "- QUIT: 退出解释器\n\n"
                       "支持的语句:\n"
                       "- LET: 变量赋值 (例: LET A = 10)\n"
                       "- PRINT: 输出表达式结果 (例: PRINT A + B)\n"
                       "- INPUT: 从用户获取输入 (例: INPUT X)\n"
                       "- GOTO: 跳转到指定行 (例: GOTO 100)\n"
                       "- IF...THEN: 条件判断 (例: IF A > 5 THEN 100)\n"
                       "- END: 结束程序执行\n"
                       "- REM: 注释 (例: REM 这是一条注释)";

    QMessageBox::information(this, "帮助信息", helpText);
}

void MainWindow::resetStatistics() {
    // 重置所有节点统计数据
    std::function<void(TreeNode*)> resetNode = [&](TreeNode* node) {
        if (!node) return;
        node->execCount = 0;
        node->trueCount = 0;
        node->falseCount = 0;
        for (auto child : node->children) resetNode(child);
    };
    resetNode(syntaxTreeRoot);
    varUsageCount.clear(); // 重置变量使用统计
}


MainWindow::TreeNode* MainWindow::parseExpression(const QString& exp) {
    const QString text = normalizeExpression(exp);
    if (text.isEmpty()) return new TreeNode(TreeNode::NODE_EXPRESSION, exp);
    static const QRegularExpression variable("^[A-Za-z_][A-Za-z0-9_]*$");
    if (variable.match(text).hasMatch())
        return new TreeNode(TreeNode::NODE_VARIABLE, text);
    bool numeric = false;
    text.toInt(&numeric);
    if (numeric) return new TreeNode(TreeNode::NODE_CONSTANT, text);

    // 在最外层选择优先级最低的运算符。幂右结合，其余同级运算左结合。
    int depth = 0, split = -1, lowest = 4;
    bool wrapped = text.startsWith('(') && text.endsWith(')');
    for (int i = 0; i < text.size(); ++i) {
        const QChar op = text[i];
        if (op == '(') { ++depth; continue; }
        if (op == ')') {
            if (--depth < 0) break;
            if (depth == 0 && i + 1 < text.size()) wrapped = false;
            continue;
        }
        if (depth != 0) continue;
        const int priority = getOperatorPriority(op);
        if (!priority || i == 0 || i + 1 == text.size()) continue;
        if (op == '-' && (text[i-1] == '(' || getOperatorPriority(text[i-1]))) continue;
        if (priority < lowest || (priority == lowest && op != '^')) {
            split = i;
            lowest = priority;
        }
    }
    if (depth == 0 && wrapped) return parseExpression(text.mid(1, text.size() - 2));
    if (depth != 0 || split < 0) return new TreeNode(TreeNode::NODE_EXPRESSION, text);

    const QChar op = text[split];
    const QString label = op == '%' ? QStringLiteral("MOD") :
                          op == '^' ? QStringLiteral("**") : QString(op);
    auto* root = new TreeNode(TreeNode::NODE_OPERATOR, label);
    root->children.append(parseExpression(text.left(split)));
    root->children.append(parseExpression(text.mid(split + 1)));
    for (int i = 0; i < 2; ++i) {
        root->children[i]->parent = root;
        root->children[i]->childIndex = i;
    }
    return root;
}

void MainWindow::traverseAndPrintTree(TreeNode* node, int indent) {

    if(!node) return;

    if (node->type == TreeNode::NODE_PROGRAM) {
        for (auto child : node->children) {
            traverseAndPrintTree(child, indent); // 从0级缩进开始
        }
        return;
    }
    // 生成缩进（4个空格为一级）
    QString indentStr(indent * 4, ' ');
    QString line = indentStr;

    if (node->lineNumber != -1) {
        line += QString("%1 ").arg(node->lineNumber);
    }

    if (node->type == TreeNode::NODE_REM) {
        QString remText = node->value;
        int remIndex = remText.indexOf("REM", 0, Qt::CaseInsensitive);
        QString keyword = "REM";
        QString comment = remText.mid(remIndex + 3).trimmed();


        line += QString("%1 %2").arg(keyword).arg(node->execCount);
        ui->treeDisplay->append(line);


        if (!comment.isEmpty()) {
            QString commentLine = QString((indent + 1) * 4, ' ') + comment;
            ui->treeDisplay->append(commentLine);
        }
        return;
    }

    line += node->value;

    // 添加执行统计信息
    switch (node->type) {
    case TreeNode::NODE_LET:
        line += QString(" %1").arg(node->execCount);
        break;
    case TreeNode::NODE_PRINT:
        line += QString(" %1").arg(node->execCount);
        break;
    case TreeNode::NODE_INPUT:
        line += QString(" %1").arg(node->execCount);
        break;
    case TreeNode::NODE_GOTO:
        line += QString(" %1").arg(node->execCount);
        break;
    case TreeNode::NODE_IF:
        line += QString(" %1 %2").arg(node->trueCount).arg(node->falseCount);
        break;
    case TreeNode::NODE_END:
        line += QString(" %1").arg(node->execCount);
        break;
    case TreeNode::NODE_VARIABLE:
        // 仅统计被使用的变量
        if (node->parent && (node->parent->type == TreeNode::NODE_LET || node->parent->type == TreeNode::NODE_INPUT)&& node->childIndex == 0) {
            line += QString(" %1").arg(varUsageCount.value(node->value, 0));
        }
        break;
    default:
        break;
    }
    ui->treeDisplay->append(line);
    // 递归处理子节点（缩进+1）
    for (auto child : node->children) {
        traverseAndPrintTree(child, indent + 1);
    }
}



