#pragma once
#include <QRectF>
class Player
{
private:
    int score;//获得的分数
    int modelWidth;//模型宽度恒为50
    int direction;//0表示不动，1表示上，2表示下，3表示左，4表示右
    QRectF model;//人物模型
public:
    Player();
    QRectF getModel();
    int getScore();
    int getWidth();
    int getDirection();
    void attainScore(int);//消除方块加分
    void changeDirection(int newDirection);//改变方向
    bool isselected=false;//表示人物是否选定了一个方块
    void move(QRectF);//人物模型移动函数
    void setScore(int);
    void setModel(QRectF);
};

