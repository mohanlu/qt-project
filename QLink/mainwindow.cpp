#include "mainwindow.h"
#include <QPainter>
#include <QPixmap>
#include <QString>
#include <QKeyEvent>
#include <QRandomGenerator>
#include <QDebug>
#include <QTimer>
#include <QFile>
#include <QDataStream>
#include <QMessageBox>
#include <QStandardPaths>
#include <QDir>
#include "./ui_mainwindow.h"
#include <QInputDialog>

MainWindow::MainWindow(bool test0,QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    ,isHintActive(false)
    ,test(test0)
{
    if(test){
        return;
    }
    ui->setupUi(this);
    pause=false;
    topX = 200;
    topY = 100;
    blockWidth = 50;
    modelWidth = 50;
    int totalWidth = topX * 2 + N * blockWidth;
    int totalHeight = topY * 2 + M * blockWidth;
    this->setFixedSize(totalWidth, totalHeight);
    this->setWindowTitle("QLink");
    type[0] = QRandomGenerator::global()->bounded(2,6);
    type[1] = QRandomGenerator::global()->bounded(1,type[0]);
    type[2] = QRandomGenerator::global()->bounded(type[0]*10+10,70) / 10;
    image[0] = QString::number(type[0]);
    image[1] = QString::number(type[1]);
    image[2] = QString::number(type[2]);
    drawLineX = 0;
    drawLineX1 = 0;
    drawLineY = 0;
    drawLineY1 = 0;
    needDrawLine = false;
    isGameOver = false;

    remainingTime = 60;// 初始时间设为60s
    countDownTimer = new QTimer(this);
    countDownTimer -> setInterval(1000);

    playerNum = 0;

    connect(countDownTimer, &QTimer::timeout, this, [this]() {
        remainingTime--;
        if (remainingTime <= 0) {
            countDownTimer -> stop();
            isGameOver = true;
        }
        this->update();  // 刷新界面，显示最新时间
    });
}

MainWindow::~MainWindow()
{
    delete ui;
    delete countDownTimer;
    delete hintTimer;
    delete buffTimer;
}

void MainWindow::paintEvent(QPaintEvent *event){
    if(test) return;
    if(playerNum == 1){
        QPainter painter(this);
        QPen borderPen;
        borderPen.setColor(Qt::black);
        borderPen.setWidth(2);
        borderPen.setStyle(Qt::SolidLine);
        painter.setPen(borderPen);
        int borderLeft = (this->width() - 400) / 2;
        int borderTop = (this->height() - 300) / 2;
        QRectF mainBorderRect(borderLeft, borderTop, 400, 300);
        painter.drawRect(mainBorderRect);
        QPixmap pic[10];
        QString a = ":/images/";
        QString b = ".png";
        pic[0].load(a + image[0] + b);
        pic[1].load(a + image[1] + b);
        pic[2].load(a + image[2] + b);//方块图案

        pic[3].load(a + "c" + b);//空地图案

        pic[4].load(a + "gege" +b);//player1图案

        pic[5].load(a + "+1" + b);//+1道具
        pic[6].load(a + "swap" + b);//打乱道具
        pic[7].load(a + "hint" + b);//提示道具

        pic[8].load(a + "save" + b);//保存
        pic[9].load(a + "load" + b);//读档
        for (int i = 0 ; i < M ; ++i){
            for (int j = 0 ; j < N ; ++j){
                if(bl[i][j].getState()==0) continue;
                else if(bl[i][j].getState()==2){
                    painter.drawPixmap(bl[i][j].getBlock(), pic[3], QRectF(0,0,450,450));

                }
                else {
                    painter.drawPixmap(bl[i][j].getBlock(), pic[bl[i][j].getColor()], QRectF(0,0,450,450));
                }
            }
        }
        painter.drawPixmap(player.getModel(), pic[4], QRectF(0,0,450,450));

        if (this->needDrawLine) {
            drawConnectLine(painter, this->bl, this->drawLineX, this->drawLineY, this->drawLineX1, this->drawLineY1);
        }

        QFont scoreFont;//分数
        scoreFont.setPointSize(16);
        scoreFont.setBold(true);
        painter.setFont(scoreFont);
        painter.setPen(Qt::black);
        QString scoreText = QString("分数: %1").arg(player.getScore());
        painter.drawText(20, 20, scoreText);

        QFont timeFont;//时间
        timeFont.setPointSize(16);
        timeFont.setBold(true);
        painter.setFont(timeFont);
        painter.setPen(Qt::blue);
        QString timeText = QString("剩余时间: %1 秒").arg(remainingTime);
        QRect timeRect(0, 20, this->width(), 50);
        painter.drawText(timeRect, Qt::AlignCenter, timeText);

        if(buff.isActiveBuff()){
            switch(buff.getBuffType()){
            case BuffType::ADD_TIME: painter.drawPixmap(buff.getBuffBlock(),pic[5],QRectF(0,0,450,450)); break;
            case BuffType::SHUFFLE: painter.drawPixmap(buff.getBuffBlock(),pic[6],QRectF(0,0,450,450)); break;
            case BuffType::HINT: painter.drawPixmap(buff.getBuffBlock(),pic[7],QRectF(0,0,450,450)); break;
            default: break;
            }
        }

        if (isHintActive && hintedBlock.first != -1) {
            int idx1 = hintedBlock.first;
            int idx2 = hintedBlock.second;
            int x1 = idx1 / N, y1 = idx1 % N;
            int x2 = idx2 / N, y2 = idx2 % N;
            QPen hintPen(Qt::red, 3, Qt::DashLine);
            painter.setPen(hintPen);
            painter.drawRect(bl[x1][y1].getBlock());
            painter.drawRect(bl[x2][y2].getBlock());
        }

        if(pause) {
            QFont pauseFont;
            pauseFont.setPointSize(20);
            pauseFont.setBold(true);
            painter.setFont(pauseFont);
            painter.setPen(Qt::red);
            QString pauseText = "暂停中";
            QRect pause(0, 50, this->width(), 40);
            painter.drawText(pause, Qt::AlignCenter, pauseText);//画出“暂停中”
            QRectF save(650,50,50,50),load(750,50,50,50);
            painter.drawPixmap(save,pic[8],QRectF(0,0,50,50));
            painter.drawPixmap(load,pic[9],QRectF(0,0,50,50));//画出存档和读档图标

        }

        if (isGameOver) {
            QFont endFont;
            endFont.setPointSize(24);
            endFont.setBold(true);
            painter.setFont(endFont);
            painter.setPen(Qt::red);
            QString endText = "游戏结束";
            QRect textRect = painter.boundingRect(QRect(0, 0, this->width(), this->height()),Qt::AlignCenter, endText);
            painter.fillRect(textRect.adjusted(-20, -10, 20, 10), QColor(0, 0, 0, 0));
            painter.drawText(textRect, Qt::AlignCenter, endText);
        }
    }

    if(playerNum == 2){
        QPainter painter(this);
        QPen borderPen;
        borderPen.setColor(Qt::black);
        borderPen.setWidth(2);
        borderPen.setStyle(Qt::SolidLine);
        painter.setPen(borderPen);
        int borderLeft = (this->width() - 400) / 2;
        int borderTop = (this->height() - 300) / 2;
        QRectF mainBorderRect(borderLeft, borderTop, 400, 300);
        painter.drawRect(mainBorderRect);
        QPixmap pic[12];
        QString a = ":/images/";
        QString b = ".png";
        pic[0].load(a + image[0] + b);
        pic[1].load(a + image[1] + b);
        pic[2].load(a + image[2] + b);//方块图案

        pic[3].load(a + "c" + b);//player1选中图案
        pic[11].load(a + "select" + b);//player2选中图案

        pic[4].load(a + "gege" +b);//player1图案
        pic[10].load(a + "meimei" + b);//player2图案

        pic[5].load(a + "+1" + b);//+1道具
        pic[6].load(a + "swap" + b);//打乱道具
        pic[7].load(a + "hint" + b);//提示道具

        pic[8].load(a + "save" + b);//保存
        pic[9].load(a + "load" + b);//读档
        for (int i = 0 ; i < M ; ++i){
            for (int j = 0 ; j < N ; ++j){
                if(bl[i][j].getState()==0) continue;
                else if(bl[i][j].getState()==2){
                    painter.drawPixmap(bl[i][j].getBlock(), pic[3], QRectF(0,0,450,450));

                }
                else if(bl[i][j].getState()==3){
                    painter.drawPixmap(bl[i][j].getBlock(), pic[11], QRectF(0,0,450,450));
                }
                else {
                    painter.drawPixmap(bl[i][j].getBlock(), pic[bl[i][j].getColor()], QRectF(0,0,450,450));
                }
            }
        }
        painter.drawPixmap(player.getModel(), pic[4], QRectF(0,0,450,450));
        painter.drawPixmap(player2.getModel(), pic[10], QRectF(0,0,450,450));

        if (this->needDrawLine) {
            drawConnectLine(painter, this->bl, this->drawLineX, this->drawLineY, this->drawLineX1, this->drawLineY1);
        }

        QFont scoreFont;//分数
        scoreFont.setPointSize(16);
        scoreFont.setBold(true);
        painter.setFont(scoreFont);
        painter.setPen(Qt::black);
        QString scoreText1 = QString("p1分数: %1").arg(player.getScore());
        painter.drawText(20, 20, scoreText1);
        QString scoreText2 = QString("p2分数: %1").arg(player2.getScore());
        painter.drawText(680, 20, scoreText2);

        QFont timeFont;//时间
        timeFont.setPointSize(16);
        timeFont.setBold(true);
        painter.setFont(timeFont);
        painter.setPen(Qt::blue);
        QString timeText = QString("剩余时间: %1 秒").arg(remainingTime);
        QRect timeRect(0, 20, this->width(), 50);
        painter.drawText(timeRect, Qt::AlignCenter, timeText);

        if(buff.isActiveBuff()){
            switch(buff.getBuffType()){
            case BuffType::ADD_TIME: painter.drawPixmap(buff.getBuffBlock(),pic[5],QRectF(0,0,450,450)); break;
            case BuffType::SHUFFLE: painter.drawPixmap(buff.getBuffBlock(),pic[6],QRectF(0,0,450,450)); break;
            case BuffType::HINT: painter.drawPixmap(buff.getBuffBlock(),pic[7],QRectF(0,0,450,450)); break;
            default: break;
            }
        }

        if (isHintActive && hintedBlock.first != -1) {
            int idx1 = hintedBlock.first;
            int idx2 = hintedBlock.second;
            int x1 = idx1 / N, y1 = idx1 % N;
            int x2 = idx2 / N, y2 = idx2 % N;
            QPen hintPen(Qt::red, 3, Qt::DashLine);
            painter.setPen(hintPen);
            painter.drawRect(bl[x1][y1].getBlock());
            painter.drawRect(bl[x2][y2].getBlock());
        }

        if(pause) {
            QFont pauseFont;
            pauseFont.setPointSize(20);
            pauseFont.setBold(true);
            painter.setFont(pauseFont);
            painter.setPen(Qt::red);
            QString pauseText = "暂停中";
            QRect pause(0, 50, this->width(), 40);
            painter.drawText(pause, Qt::AlignCenter, pauseText);//画出“暂停中”
            QRectF save(650,50,50,50),load(750,50,50,50);
            painter.drawPixmap(save,pic[8],QRectF(0,0,50,50));
            painter.drawPixmap(load,pic[9],QRectF(0,0,50,50));//画出存档和读档图标

        }

        if (isGameOver) {
            QFont endFont;
            endFont.setPointSize(24);
            endFont.setBold(true);
            painter.setFont(endFont);
            painter.setPen(Qt::red);
            QString endText = "游戏结束";
            QRect textRect = painter.boundingRect(QRect(0, 0, this->width(), this->height()),Qt::AlignCenter, endText);
            painter.fillRect(textRect.adjusted(-20, -10, 20, 10), QColor(0, 0, 0, 0));
            painter.drawText(textRect, Qt::AlignCenter, endText);
        }
    }
    if (playerNum == 0) { // 开始界面
        QPainter painter(this);
        this->setFixedSize(800, 500); // 设置开始界面大小

        // 绘制标题
        QFont titleFont("Arial", 28, QFont::Bold);
        painter.setFont(titleFont);
        painter.setPen(Qt::darkBlue);
        QString title = "QLink 游戏";
        QRect titleRect(0, 0, width(), 50);
        painter.drawText(titleRect, Qt::AlignCenter, title);

        // 绘制按钮
        QFont btnFont("Arial", 16);
        painter.setFont(btnFont);

        // 单人游戏按钮
        QRectF singleBtn(width()/2 - 100, 150, 200, 50);
        painter.setPen(Qt::black);
        painter.setBrush(Qt::lightGray);
        painter.drawRoundedRect(singleBtn, 10, 10);
        painter.drawText(singleBtn, Qt::AlignCenter, "单人游戏");

        // 双人游戏按钮
        QRectF multiBtn(width()/2 - 100, 230, 200, 50);
        painter.drawRoundedRect(multiBtn, 10, 10);
        painter.drawText(multiBtn, Qt::AlignCenter, "双人游戏");

        // 退出游戏按钮
        QRectF exitBtn(width()/2 - 100, 310, 200, 50);
        painter.drawRoundedRect(exitBtn, 10, 10);
        painter.drawText(exitBtn, Qt::AlignCenter, "退出游戏");

        // 绘制右上角load图标
        QPixmap loadPic(":/images/load.png");
        QRectF load(750,50,50,50);
        painter.drawPixmap(load,loadPic,QRectF(0,0,50,50));
        return;
    }
}

void MainWindow::swap(Block &a, Block &b){
    int tmp0 = a.getState();
    int tmp = a.getColor();
    a.changeColor(b.getColor());
    b.changeColor(tmp);
    a.changeState(b.getState());
    b.changeState(tmp0);
}

void MainWindow::keyPressEvent(QKeyEvent *event){
    if(test) return;
    switch (event->key()) {
    case Qt::Key_W:{
        if(playerNum == 1 ||playerNum == 2){
            player.changeDirection(1);
            break;
        }
    }
    case Qt::Key_S:{
        if(playerNum == 1 ||playerNum == 2){
            player.changeDirection(2);
            break;
        }
    }
    case Qt::Key_A:{
        if(playerNum == 1 ||playerNum == 2){
            player.changeDirection(3);
            break;
        }
    }
    case Qt::Key_D:{
        if(playerNum == 1 ||playerNum == 2){
            player.changeDirection(4);
            break;
        }
    }
    case Qt::Key_Up:{
        if(playerNum == 2){
            player2.changeDirection(1);
        }
        break;
    }
    case Qt::Key_Down:{
        if(playerNum == 2){
            player2.changeDirection(2);
        }
        break;
    }
    case Qt::Key_Left:{
        if(playerNum == 2){
            player2.changeDirection(3);
        }
        break;
    }
    case Qt::Key_Right:{
        if(playerNum == 2){
            player2.changeDirection(4);
        }
        break;
    }
    case Qt::Key_Space:
    case Qt::Key_P: {
        if(isGameOver) return;
        if(pause){
            pause = false;
            countDownTimer->start();
            if(playerNum==1){
                if(isHintActive) hintTimer->start();
                buffTimer->start();
            }
        }
        else{
            pause = true;
            countDownTimer->stop();
            if(playerNum == 1){
                if(isHintActive) hintTimer->stop();
                buffTimer->stop();
            }
        }
        update();
        break;
    }
    }
    modelMove();
    update();
}

bool MainWindow::ifCanMove(const QRectF &newPosition) {
    if(playerNum == 0) return false;
    if(playerNum == 1 || (playerNum == 2 && player.getDirection()!=0)){
        int y = (newPosition.x()-200) / blockWidth,x = (newPosition.y()-100) / blockWidth;//所在位置
        QRectF select;
        if(player.isselected) select=selected.getBlock();
        int y1 = (select.x()-200) / blockWidth,x1 = (select.y()-100) / blockWidth;
        if(newPosition.x() < 0 || newPosition.x() > 750 || newPosition.y() < 0 || newPosition.y() > 450) return false;
        else if(newPosition.x()>=0&&newPosition.x()<200||newPosition.x()>=600&&newPosition.x()<=750||newPosition.y()>=0&&newPosition.y()<100||newPosition.y()<=450&&newPosition.y()>=400) return true;
        else{
            if(bl[x][y].getState()==0) return true;
            else if(bl[x][y].getState()==1){
                if(!player.isselected){
                    bl[x][y].changeState(2);
                    selected=bl[x][y];
                    player.isselected=true;
                    return false;
                }
                else if(isEliminated(bl,x,y,x1,y1)){
                    if(bl[x][y].getColor()==bl[x1][y1].getColor()){
                        this->drawLineX = x;
                        this->drawLineY = y;
                        this->drawLineX1 = x1;
                        this->drawLineY1 = y1;
                        this->needDrawLine = true;
                        bl[x][y].changeState(0);
                        bl[x1][y1].changeState(0);
                        this->update();
                        if (isHintActive && ((bl[hintedBlock.first / N][hintedBlock.first % N].getState()==0) || (bl[hintedBlock.second / N][hintedBlock.second % N].getState()==0) ) && playerNum == 1) {
                            updateHint();
                        }
                        player.isselected=false;
                        player.attainScore(10);
                        QTimer::singleShot(100, this, [=]() {
                            this->needDrawLine = false;
                            this->update();
                        });
                        if(!hasSolution(bl)) isGameOver=true;
                        return false;
                    }
                    else{
                        bl[x1][y1].changeState(1);
                        player.isselected=false;
                        return false;
                    }
                }
                else {
                    bl[x1][y1].changeState(1);
                    player.isselected=false;
                    return false;
                }
            }
            else return false;
        }
    }
    if(playerNum == 2 && player2.getDirection()!=0){
        int y = (newPosition.x()-200) / blockWidth,x = (newPosition.y()-100) / blockWidth;//所在位置
        QRectF select;
        if(player2.isselected) select=selected2.getBlock();
        int y1 = (select.x()-200) / blockWidth,x1 = (select.y()-100) / blockWidth;
        if(newPosition.x() < 0 || newPosition.x() > 750 || newPosition.y() < 0 || newPosition.y() > 450) return false;
        else if(newPosition.x()>=0&&newPosition.x()<200||newPosition.x()>=600&&newPosition.x()<=750||newPosition.y()>=0&&newPosition.y()<100||newPosition.y()<=450&&newPosition.y()>=400) return true;
        else{
            if(bl[x][y].getState()==0) return true;
            else if(bl[x][y].getState()==1){
                if(!player2.isselected){
                    bl[x][y].changeState(3);
                    selected2=bl[x][y];
                    player2.isselected=true;
                    return false;
                }
                else if(isEliminated(bl,x,y,x1,y1)){
                    if(bl[x][y].getColor()==bl[x1][y1].getColor()){
                        this->drawLineX = x;
                        this->drawLineY = y;
                        this->drawLineX1 = x1;
                        this->drawLineY1 = y1;
                        this->needDrawLine = true;
                        bl[x][y].changeState(0);
                        bl[x1][y1].changeState(0);
                        this->update();
                        player2.isselected=false;
                        player2.attainScore(10);
                        QTimer::singleShot(100, this, [=]() {
                            this->needDrawLine = false;
                            this->update();
                        });
                        if(!hasSolution(bl)) isGameOver=true;
                        return false;
                    }
                    else{
                        bl[x1][y1].changeState(1);
                        player2.isselected=false;
                        return false;
                    }
                }
                else {
                    bl[x1][y1].changeState(1);
                    player2.isselected=false;
                    return false;
                }
            }
            else return false;
        }
    }
    else return false;
}

void MainWindow::modelMove(){
    if(playerNum == 0) return;
    if(playerNum == 1){
        if(pause) {
            player.changeDirection(0);
            return;
        }
        if(isGameOver) return;
        QRectF currentPosition = player.getModel(), newPosition = currentPosition;
        switch (player.getDirection()) {
        case 1: newPosition.translate(0, -blockWidth); break;
        case 2: newPosition.translate(0, +blockWidth); break;
        case 3: newPosition.translate(-blockWidth, 0); break;
        case 4: newPosition.translate(+blockWidth, 0); break;
        default: return;
        }
        if(ifCanMove(newPosition)){
            player.move(newPosition);
        }
        player.changeDirection(0);
        if (isTouchBuff()) {
            useBuff(buff.getBuffType());
            buff.pickBuff();
        }
        this->update();
    }
    if(playerNum == 2){
        if(pause) {
            player.changeDirection(0);
            player2.changeDirection(0);
            return;
        }
        if(isGameOver) return;
        if(player2.getDirection()==0){
            QRectF currentPosition = player.getModel(), newPosition = currentPosition;
            switch (player.getDirection()) {
            case 1: newPosition.translate(0, -blockWidth); break;
            case 2: newPosition.translate(0, +blockWidth); break;
            case 3: newPosition.translate(-blockWidth, 0); break;
            case 4: newPosition.translate(+blockWidth, 0); break;
            default: return;
            }
            if(ifCanMove(newPosition)){
                player.move(newPosition);
            }
            player.changeDirection(0);
        }
        else{
            QRectF currentPosition = player2.getModel(), newPosition = currentPosition;
            switch (player2.getDirection()) {
            case 1: newPosition.translate(0, -blockWidth); break;
            case 2: newPosition.translate(0, +blockWidth); break;
            case 3: newPosition.translate(-blockWidth, 0); break;
            case 4: newPosition.translate(+blockWidth, 0); break;
            default: return;
            }
            if(ifCanMove(newPosition)){
                player2.move(newPosition);
            }
            player2.changeDirection(0);
        }
    }

}

bool MainWindow::isEliminated(QVector<QVector<Block>> &bl,int x,int y, int x1,int y1){
    if(isLine(bl,x,y,x1,y1)||isL(bl,x,y,x1,y1)||is2Line(bl,x,y,x1,y1)) return true;
    else return false;
}

bool MainWindow::isLine(QVector<QVector<Block>> &bl,int x,int y,int x1,int y1){
    if(x==x1){
        if(y==y1+1||y1==y+1) return true;
        else if(y>y1){
            for(int i=y1+1;i<y;++i){
                if(bl[x][i].getState()!=0) return false;
            }
            return true;
        }
        else{
            for(int i=y+1;i<y1;++i){
                if(bl[x][i].getState()!=0)return false;
            }
            return true;
        }
    }
    else if(y==y1){
        if(x==x1+1||x1==x+1) return true;
        else if(x>x1){
            for(int i=x1+1;i<x;++i){
                if(bl[i][y].getState()!=0) return false;
            }
            return true;
        }
        else{
            for(int i=x+1;i<x1;++i){
                if(bl[i][y].getState()!=0)return false;
            }
            return true;
        }
    }
    else return false;
}

bool MainWindow::isL(QVector<QVector<Block>> &bl,int x,int y,int x1,int y1){
    bool b1=isLine(bl,x,y,x1,y)&&isLine(bl,x1,y,x1,y1)&&(bl[x1][y].getState()==0);
    bool b2=isLine(bl,x,y,x,y1)&&isLine(bl,x,y1,x1,y1)&&(bl[x][y1].getState()==0);
    if(b1||b2) return true;
    else return 0;
}

bool MainWindow::is2Line(QVector<QVector<Block>> &bl,int x,int y,int x1,int y1){
    for (int k = 0; k < bl[0].size(); ++k) {
        bool pathValid = (bl[x][k].getState() == 0)&& (bl[x1][k].getState() == 0)&& isLine(bl, x, y, x, k)&& isLine(bl, x, k, x1, k)&& isLine(bl, x1, k, x1, y1);
        if (pathValid) {
            return true;
        }
    }

    for (int k = 0; k < bl.size(); ++k) {
        bool pathValid = (bl[k][y].getState() == 0)&& (bl[k][y1].getState() == 0)&& isLine(bl, x, y, k, y)&& isLine(bl, k, y, k, y1)&& isLine(bl, k, y1, x1, y1);
        if (pathValid) {
            return true;
        }
    }
    return false;
}

QPointF MainWindow::getBlockCentre(int x, int y) {
    qreal blockLeft = topX + y * blockWidth;
    qreal blockTop = topY + x * blockWidth;
    return QPointF(blockLeft + blockWidth/2, blockTop + blockWidth/2);
}

void MainWindow::drawConnectLine(QPainter &painter, QVector<QVector<Block>> &bl, int x, int y, int x1, int y1) {
    QPen pen;
    pen.setColor(Qt::blue);
    pen.setWidth(2);
    pen.setStyle(Qt::SolidLine);
    painter.setPen(pen);
    QPointF start = getBlockCentre(x, y);
    QPointF end = getBlockCentre(x1, y1);
    if (isLine(bl, x, y, x1, y1)) {
        painter.drawLine(start, end);
        return;
    }
    if (isL(bl, x, y, x1, y1)) {
        QPointF turnPoint;
        if (isLine(bl, x, y, x1, y) && bl[x1][y].getState() == 0) {
            turnPoint = getBlockCentre(x1, y);
        } else {
            turnPoint = getBlockCentre(x, y1);
        }
        painter.drawLine(start, turnPoint);
        painter.drawLine(turnPoint, end);
        return;
    }
    if (is2Line(bl, x, y, x1, y1)) {
        QPointF turn1, turn2;
        for (int k = 0; k < bl[0].size(); ++k) {
            if (bl[x][k].getState() == 0 && bl[x1][k].getState() == 0
                && isLine(bl, x, y, x, k) && isLine(bl, x, k, x1, k) && isLine(bl, x1, k, x1, y1)) {
                turn1 = getBlockCentre(x, k);
                turn2 = getBlockCentre(x1, k);
                goto drawTwoTurnLine;
            }
        }
        for (int k = 0; k < bl.size(); ++k) {
            if (bl[k][y].getState() == 0 && bl[k][y1].getState() == 0
                && isLine(bl, x, y, k, y) && isLine(bl, k, y, k, y1) && isLine(bl, k, y1, x1, y1)) {
                turn1 = getBlockCentre(k, y);
                turn2 = getBlockCentre(k, y1);
                goto drawTwoTurnLine;
            }
        }

    drawTwoTurnLine:
        painter.drawLine(start, turn1);
        painter.drawLine(turn1, turn2);
        painter.drawLine(turn2, end);
        return;
    }
}

bool MainWindow::hasSolution(QVector<QVector<Block>> &bl){
    for(int i = 0;i < row;++i){
        for(int k = 0;k < line;++k){
            if(bl[i][k].getState()==0) continue;
            else{
                for(int j = 0;j < row;++j){
                    for(int l = 0;l < line;++l){
                        if(j==i&&k==l||bl[j][l].getState()==0) continue;
                        else if(isEliminated(bl,i,k,j,l) && bl[i][k].getColor() == bl[j][l].getColor()) return true;
                        else continue;
                    }
                }
            }
        }
    }
    if(!test){
        countDownTimer->stop();
        if(playerNum == 1){
            buffTimer->stop();
            hintTimer->stop();
        }
    }
    return false;
}

void MainWindow::initBuff(){
    buffTime = 15;
    hintTime = 10;
    buffTimer = new QTimer(this);
    buffTimer->setInterval(1000);
    buffTimer->start();
    connect(buffTimer, &QTimer::timeout, this, [this]() {
        buffTime--;
        if (buffTime <= 0) {
            createBuff();
            buffTime = 15;
        }
    });
    hintTimer = new QTimer(this);
    hintTimer->setInterval(1000);
    connect(hintTimer, &QTimer::timeout, this, [this](){
        hintTime--;
        if(hintTime<=0){
            endHint();
            hintTimer->stop();
            hintTime = 10;
        }
    });
}

void MainWindow::createBuff(){
    if(isGameOver) return;
    QVector<QPair<int, int>> emptyPositions;//用来标记所有空地的坐标
    for (int i = 0; i < M; ++i) {
        for (int j = 0; j < N; ++j) {
            if (bl[i][j].getState() == 0) {
                emptyPositions.append({i, j});
            }
        }
    }
    if (emptyPositions.isEmpty()) return;//初始地图不放置道具
    auto [x, y] = emptyPositions[QRandomGenerator::global()->bounded(emptyPositions.size())];
    int buffX = topX + y * blockWidth;
    int buffY = topY + x * blockWidth;//道具坐标
    BuffType randomType = static_cast<BuffType>(QRandomGenerator::global()->bounded(1, 4));
    buff.setBuff(buffX, buffY, randomType, blockWidth);
    update(); // 刷新界面显示道具
}

bool MainWindow::isTouchBuff(){
    if(player.getModel().intersects(buff.getBuffBlock())&&buff.isActiveBuff()) return true;
    else return false;
}

void MainWindow::useBuff(BuffType type){
    switch(type){
    case BuffType::ADD_TIME: remainingTime += 30; break;

    case BuffType::SHUFFLE:
    {
        QVector<QPair<int, int>> notEmptyPositions;
        for (int i = 0; i < M; ++i) {
            for (int j = 0; j < N; ++j) {
                if (bl[i][j].getState() != 0) {
                    notEmptyPositions.append({i, j});
                }
            }
        }
        for(int i=0;i<M;++i){
            for(int j=0;j<N;++j){
                if(bl[i][j].getState()==0) continue;
                auto [x, y] = notEmptyPositions[QRandomGenerator::global()->bounded(notEmptyPositions.size())];
                swap(bl[i][j],bl[x][y]);
                if(player.isselected&&selected == bl[i][j]) {
                    selected=bl[x][y];
                    continue;
                }
                if(player.isselected&&selected == bl[x][y]) selected=bl[i][j];
            }
        }
        if(isHintActive) updateHint();
        break;
    }

    case BuffType::HINT:
    {
        isHintActive = true;
        hintTime = 10;
        hintTimer->start();
        updateHint();
        break;
    }
    default:
        break;
    }
}

void MainWindow::updateHint(){
    for (int i1 = 0; i1 < M; ++i1) {
        for (int j1 = 0; j1 < N; ++j1) {
            if (bl[i1][j1].getState() == 0) continue;

            for (int i2 = i1; i2 < M; ++i2) {
                for (int j2 = (i2 == i1) ? j1 + 1 : 0; j2 < N; ++j2) {
                    if (bl[i2][j2].getState() == 0) continue;
                    if (bl[i1][j1].getColor() == bl[i2][j2].getColor() &&
                        isEliminated(bl, i1, j1, i2, j2)) {
                        hintedBlock = {i1 * N + j1, i2 * N + j2};
                        update();
                        return;
                    }
                }
            }
        }
    }
    endHint();
}

void MainWindow::endHint(){
    isHintActive = false;
    hintedBlock = {-1, -1};
    update();
}

void MainWindow::save(){
    if(playerNum == 0) return;
    QString appDataLocation = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir dir(appDataLocation);
    if (!dir.exists()) {
        bool success = dir.mkpath(".");
        if (!success) {
            QMessageBox::warning(this, "存档失败", "无法创建应用数据目录！");
            return;
        }
    }
    QString filename = appDataLocation + "/save.dat";
    QFile file(filename);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        QMessageBox::warning(this, "存档失败", "无法创建存档文件：" + file.errorString());
        qDebug() << "Failed to open file for writing:" << file.errorString();
        return;
    }
    QDataStream out(&file);
    if(playerNum == 1){
        out.setVersion(QDataStream::Qt_6_0);
        out << row;
        out << line;
        out << image[0] << image[1] << image[2];
        out << playerNum;
        out << player.getModel();
        out << player.getScore();
        out << remainingTime;
        out << buffTime;
        out << isHintActive;
        out << hintTime;
        out << buff.getBuffType();
        out << buff.isActiveBuff();
        out << buff.getBuffBlock();
        out << hintedBlock.first;
        out << hintedBlock.second;

        for (int i = 0; i < M; ++i) {
            for (int j = 0; j < N; ++j) {
                out << bl[i][j].getState();
                out << bl[i][j].getColor();
                out << bl[i][j].getBlock();
            }
        }
    }
    if(playerNum == 2){
        out.setVersion(QDataStream::Qt_6_0);
        out << row;
        out << line;
        out << image[0] << image[1] << image[2];
        out << playerNum;
        out << player.getModel();
        out << player.getScore();
        out << player2.getModel();
        out << player2.getScore();
        out << remainingTime;


        for (int i = 0; i < M; ++i) {
            for (int j = 0; j < N; ++j) {
                out << bl[i][j].getState();
                out << bl[i][j].getColor();
                out << bl[i][j].getBlock();
            }
        }
    }
    file.close();
    QMessageBox::information(this, "存档成功", "游戏进度已保存！");
}

void MainWindow::load() {
    QString appDataLocation = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QString filename = appDataLocation + "/save.dat";
    QFile file(filename);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "读档失败", "无法读取存档文件！");
        return;
    }

    if(file.size()==0){
        QMessageBox::warning(this, "读档失败", "存档为空！");
        return;
    }

    pause = true;
    QDataStream in(&file);
    in.setVersion(QDataStream::Qt_6_0);
    in >> row;
    in >> line;
    in >> image[0] >> image[1] >> image[2];
    in >> playerNum;
    if(playerNum == 1){
        QRectF playerBlock;
        int score;
        int countTime,bufftime,hinttime;
        BuffType buffType;
        bool isBuffActive,isHint;
        QRectF buffBlock;

        in >> playerBlock;
        in  >> score;
        in >> countTime;
        in >> bufftime;
        in >> isHint;
        in >> hinttime;
        in >> buffType;
        in >> isBuffActive;
        in >> buffBlock;
        in >> hintedBlock.first;
        in >> hintedBlock.second;

        player.setModel(playerBlock);
        player.setScore(score);
        remainingTime = countTime;
        buffTime = bufftime;
        isHintActive=isHint;
        if(isHintActive){
            hintTime = hinttime;
        }
        if(isBuffActive){
            buff.setBuff(buffBlock.x(),buffBlock.y(),buffType,50);
        }

        for (int i = 0; i < M; ++i) {
            for (int j = 0; j < N; ++j) {
                int state;
                int color;
                QRectF blockRect;
                in >> state >> color >> blockRect;
                bl[i][j].changeState(state);
                bl[i][j].changeColor(color);
                bl[i][j].setBlock(blockRect);
            }
        }
    }
    if(playerNum == 2){
        QRectF playerBlock1,playerBlock2;
        int score1,score2;
        int countTime;

        in >> playerBlock1;
        in >> score1;
        in >> playerBlock2;
        in >> score2;
        in >> countTime;

        player.setModel(playerBlock1);
        player.setScore(score1);
        remainingTime = countTime;
        player2.setModel(playerBlock2);
        player2.setScore(score2);

        for (int i = 0; i < M; ++i) {
            for (int j = 0; j < N; ++j) {
                int state;
                int color;
                QRectF blockRect;
                in >> state >> color >> blockRect;
                bl[i][j].changeState(state);
                bl[i][j].changeColor(color);
                bl[i][j].setBlock(blockRect);
            }
        }
    }
    file.close();
    QMessageBox::information(this, "读档成功", "已恢复游戏进度！");
    update();
}

void MainWindow::mousePressEvent(QMouseEvent *event){
    if(test) return;
    if(playerNum == 1 || playerNum==2){
        if (!pause) {
            QMainWindow::mousePressEvent(event);
            return;
        }
        QRectF saveRect(650, 50, 50, 50);
        QRectF loadRect(750, 50,50, 50);

        if (saveRect.contains(event->pos())) {
            save();
        } else if (loadRect.contains(event->pos())) {
            load();
        }

        QMainWindow::mousePressEvent(event);
    }
    if (playerNum == 0) {
        QPoint pos = event->pos();
        QRectF singleBtn(width()/2 - 100, 150, 200, 50);
        if (singleBtn.contains(pos)) {
            bool ok;
            row = QInputDialog::getInt(
                this,
                "地图设置",
                "请输入行数（1-6）:",
                M,  // 默认值使用原有M的初始值
                1,  // 最小值
                6,  // 最大值
                1,  // 步长
                &ok
                );
            if (!ok) {
                row = M;
            }

            // 输入列数（1-8）
            line = QInputDialog::getInt(
                this,
                "地图设置",
                "请输入列数（1-8）:",
                N,  // 默认值使用原有N的初始值
                1,  // 最小值
                8,  // 最大值
                1,  // 步长
                &ok
                );
            if (!ok) {
                line = N;
            }
            bl.resize(M);
            for(int i = 0;i < M;++i){
                for(int j = 0;j < N;++j){
                    if(i < row && j < line){
                        Block newblock(topX+j*blockWidth,topY+i*blockWidth,blockWidth,blockWidth,(i+1)*(j+1)%3,1);
                        bl[i].append(newblock);
                    }

                    else{
                        Block newblock(topX+j*blockWidth,topY+i*blockWidth,blockWidth,blockWidth,(i+1)*(j+1)%3,0);
                        bl[i].append(newblock);
                    }
                }
            }
            for(int i = 0;i < row;++i){
                for(int j = 0;j < line;++j){
                    swap(bl[i][j],bl[QRandomGenerator::global()->bounded(0,row)][QRandomGenerator::global()->bounded(0,line)]);
                }
            }
            playerNum = 1;
            initBuff();
            countDownTimer->start();
            update();
            if(!hasSolution(bl)) isGameOver = true;
            return;
        }

        // 双人游戏按钮区域
        QRectF multiBtn(width()/2 - 100, 230, 200, 50);
        if (multiBtn.contains(pos)) {
            bool ok;
            row = QInputDialog::getInt(
                this,
                "地图设置",
                "请输入行数（1-6）:",
                M,  // 默认值使用原有M的初始值
                1,  // 最小值
                6,  // 最大值
                1,  // 步长
                &ok
                );
            if (!ok) {
                row = M;
            }

            // 输入列数（1-8）
            line = QInputDialog::getInt(
                this,
                "地图设置",
                "请输入列数（1-8）:",
                N,  // 默认值使用原有N的初始值
                1,  // 最小值
                8,  // 最大值
                1,  // 步长
                &ok
                );
            if (!ok) {
                line = N;
            }
            bl.resize(M);
            for(int i = 0;i < M;++i){
                for(int j = 0;j < N;++j){
                    if(i < row && j < line){
                        Block newblock(topX+j*blockWidth,topY+i*blockWidth,blockWidth,blockWidth,(i+1)*(j+1)%3,1);
                        bl[i].append(newblock);
                    }
                    else{
                        Block newblock(topX+j*blockWidth,topY+i*blockWidth,blockWidth,blockWidth,(i+1)*(j+1)%3,0);
                        bl[i].append(newblock);
                    }
                }
            }
            for(int i = 0;i < row;++i){
                for(int j = 0;j < line;++j){
                    swap(bl[i][j],bl[QRandomGenerator::global()->bounded(0,row)][QRandomGenerator::global()->bounded(0,line)]);
                }
            }
            playerNum = 2;
            countDownTimer->start();
            buffTimer = new QTimer(this);
            buffTimer->setInterval(1000);
            connect(buffTimer, &QTimer::timeout, this, [this]() {
                buffTime--;
                if (buffTime <= 0) {
                    createBuff();
                    buffTime = 15;
                }
            });
            hintTimer = new QTimer(this);
            hintTimer->setInterval(1000);
            connect(hintTimer, &QTimer::timeout, this, [this](){
                hintTime--;
                if(hintTime<=0){
                    endHint();
                    hintTimer->stop();
                    hintTime = 10;                    }
            });
            update();
            if(!hasSolution(bl)) isGameOver = true;
            return;
        }

        // 退出游戏按钮区域
        QRectF exitBtn(width()/2 - 100, 310, 200, 50);
        if (exitBtn.contains(pos)) {
            close();
            return;
        }

        //读取存档按钮区域
        QRectF loadRect(750, 50, 50, 50);
        if (loadRect.contains(pos)) {
            bl.resize(M);
            for(int i = 0;i < M;++i){
                for(int j = 0;j < N;++j){
                    Block newblock(topX+j*blockWidth,topY+i*blockWidth,blockWidth,blockWidth,(i+1)*(j+1)%3,0);
                    bl[i].append(newblock);
                }
            }
            load();
            buffTimer = new QTimer(this);
            buffTimer->setInterval(1000);
            connect(buffTimer, &QTimer::timeout, this, [this]() {
                buffTime--;
                if (buffTime <= 0) {
                    createBuff();
                    buffTime = 15;
                }
            });
            hintTimer = new QTimer(this);
            hintTimer->setInterval(1000);
            connect(hintTimer, &QTimer::timeout, this, [this](){
                hintTime--;
                if(hintTime<=0){
                    endHint();
                    hintTimer->stop();
                    hintTime = 10;                    }
            });

            return;
        }
    }
}
