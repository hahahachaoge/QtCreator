#ifndef TANK_H
#define TANK_H

class Tank {
public:
    // 坦克大小
    static const int SIZE = 45;
    // 坐标（像素）
    int x;
    int y;
    // 方向：0=上，1=右，2=下，3=左
    int dir;
    // 移动速度（像素/帧）
    int speed;
    bool isAlive;

    // 构造函数：初始化坦克的初始位置、方向
    Tank(int startX, int startY, int startDir);
};

#endif // TANK_H
