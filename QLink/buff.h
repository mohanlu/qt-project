#pragma once
#include <QRectF>
#include <QDataStream>
enum class BuffType {
    NONE = 0,
    ADD_TIME,    // +30秒时间
    SHUFFLE,     // 方块重排
    HINT         // 10秒提示
};

inline QDataStream& operator<<(QDataStream& out, const BuffType& type) {
    out << static_cast<int>(type);
    return out;
}

inline QDataStream& operator>>(QDataStream& in, BuffType& type) {
    int temp;
    in >> temp;
    type = static_cast<BuffType>(temp);
    return in;
}

class Buff
{
private:
    QRectF BuffRect;// 道具位置矩形
    BuffType type;// 道具类型
    bool isActive;// 是否有效（未被拾取）
    int BuffSize;
public:
    Buff(): type(BuffType::NONE), isActive(false), BuffSize(50) {};//构造函数

    QRectF getBuffBlock(){
        return BuffRect;
    }//获取道具方块

    BuffType getBuffType(){
        return type;
    }//获取道具类型

    void pickBuff(){
        isActive = false;
    }//拾取道具,使道具失效

    bool isActiveBuff(){
        return isActive;
    }//判断道具是否有效

    void setBuff(int x, int y, BuffType buffType, int size = 50) {
        BuffRect = QRectF(x, y, size, size);
        type = buffType;
        isActive = true;
        BuffSize = size;
    }//初始化一个道具
};

