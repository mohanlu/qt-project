#pragma once
#include <QMainWindow>
#include <QPainter>
#include <QRandomGenerator>
#include "block.h"
#include "player.h"
#include <QVector>
#include <QKeyEvent>
#include <QPair>
#include <QMouseEvent>
#include "buff.h"
QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(bool test0 = false,QWidget *parent = nullptr);
    ~MainWindow();
    int getTopX() const{
        return topX;
    }
    int getTopY() const{
        return topY;
    }
    int getWidth() const{
        return blockWidth;
    }
    void swap(Block &a,Block &b);//随机交换列表里的图片来打乱
    void modelMove();//根据direction来移动人物模型
    bool ifCanMove(const QRectF &);//判断下次移动是否成立（包括边界和消除）
    bool isEliminated(QVector<QVector<Block>>&,int,int,int,int);//判断是否可以用两根以内的折线连接
    bool isLine(QVector<QVector<Block>>&,int,int,int,int);//判断是否可以用直线消除
    bool isL(QVector<QVector<Block>>&,int,int,int,int);//判断是否能L形连接（即一次折线）
    bool is2Line(QVector<QVector<Block>>&,int,int,int,int);//判断是否能用两根折线连接
    QPointF getBlockCentre(int,int);//获得方块中心坐标，方便消除时画折线
    void drawConnectLine(QPainter&,QVector<QVector<Block>>&,int,int,int,int);//消除时画出折线
    bool hasSolution(QVector<QVector<Block>>&);//判断是否还有解
    void initBuff();//初始化地图中的道具
    void createBuff();//在空地随机生成道具
    bool isTouchBuff();//检测角色与道具碰撞
    void useBuff(BuffType);//执行道具效果
    void updateHint();//刷新提示
    void endHint();// 结束提示效果
    void load();//读档
    void save();//存档

protected:
    void paintEvent(QPaintEvent *) override;//重写画图函数
    void keyPressEvent(QKeyEvent *) override;//重写键盘函数
    void mousePressEvent(QMouseEvent *) override;//重写鼠标函数
private:
    Ui::MainWindow *ui;
    int M = 6, N = 8;//初始地图的大小
    int topX;
    int topY;
    int blockWidth;//方块的大小
    int modelWidth;//玩家方块的大小
    int drawLineX;
    int drawLineY;
    int drawLineX1;
    int drawLineY1;
    bool needDrawLine = false;
    int type[3];//3种类型的图片
    QString image[3];//3种类型的图片
    QVector<QVector<Block>> bl;//存放Block类的数组
    Player player,player2;//存放玩家
    Block selected,selected2;//已选中的方块
    bool isGameOver;//判断游戏是否结束
    QTimer *countDownTimer;// 倒计时定时器
    int remainingTime;// 剩余时间（秒）
    Buff buff;// 当前地图中的道具
    QTimer* buffTimer;// 道具生成定时器（控制生成频率）
    QTimer* hintTimer;// hint道具的10秒倒计时器
    int buffTime;
    int hintTime;
    QPair<int, int> hintedBlock;// 提示的方块坐标（x1,y1）
    bool isHintActive;// 是否处于提示状态
    bool pause;//判断是否处于暂停状态
    int playerNum;//0表示开始菜单，1表示1个玩家，2表示两个玩家
    bool test;
    int row,line;//row表示行数，line表示列数
};
