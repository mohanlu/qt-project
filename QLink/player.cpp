#include "player.h"
#include <QRectF>
#include <QRandomGenerator>
Player::Player() {
    direction = 0;
    modelWidth = 50;
    int flag=QRandomGenerator::global()->bounded(2);//0表示生成在地图左侧，1表示右侧
    score = 0;
    if(flag){
        model = QRectF(0+QRandomGenerator::global()->bounded(4)*modelWidth,0+QRandomGenerator::global()->bounded(10)*modelWidth,modelWidth,modelWidth);
    }
    else{
        model = QRectF(600+QRandomGenerator::global()->bounded(4)*modelWidth,0+QRandomGenerator::global()->bounded(10)*modelWidth,modelWidth,modelWidth);
    }
}

QRectF Player::getModel(){
    return model;
}

int Player::getScore(){
    return score;
}

int Player::getWidth(){
    return modelWidth;
}

int Player::getDirection(){
    return direction;
}

void Player::attainScore(int attain){
    score += attain;
}

void Player::changeDirection(int newDirection){
    direction = newDirection;
}

void Player::move(QRectF newPosition){
    model = newPosition;
}

void Player::setScore(int score0){
    score = score0;
}

void Player::setModel(QRectF model0){
    model = model0;
}
