#pragma once
#include<Qwidget>
#include<QRectF>
class Block
{
private:
    QRectF block0;
    int state = 1;//0表示空，1表示未被选中，2表示被player1选中,3表示被player2选中
    int color;
public:
    Block(){};
    Block(int x,int y,int width,int height){
        block0 = QRectF(x,y,width,height);
    }//构造函数
    Block(int x,int y,int width,int height,int color0,int state0){
        block0 = QRectF(x,y,width,height);
        color = color0;
        state = state0;
    }//构造函数
    QRectF getBlock(){
        return block0;
    }//获取方块的位置
    int getColor(){
        return color;
    }//获取方块的时间
    int getState(){
        return state;
    }//获取方块的状态
    void changeState(int newState){
        state = newState;
    }//改变方块的状态
    void changeColor(int newColor){
        color = newColor;
    }//改变方块的颜色
    void moveBlock(int x,int y){
        x = 200 + x * 50;
        y = 100 + y * 50;
        block0.setX(x);
        block0.setY(y);
    }//移动方块的位置
    ~Block(){}
    bool operator==(Block &b){
        if(block0.x()==b.getBlock().x()&&block0.y()==b.getBlock().y()) return true;
        else return false;
    }
    void setBlock(QRectF block){
        block0=block;
    }
};

