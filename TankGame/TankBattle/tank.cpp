#include "tank.h"

// 初始化坦克：参数是初始坐标、初始方向
Tank::Tank(int startX, int startY, int startDir) {
    x = startX;
    y = startY;
    dir = startDir;
    speed = 5;  // 移动速度设为5像素/帧
    isAlive = true; // 开局坦克默认存活
}
