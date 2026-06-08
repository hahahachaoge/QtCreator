#include "bullet.h"
#include "tank.h"

Bullet::Bullet() {
    isActive = false;
    speed = 5;  // 炮弹速度比坦克快
    // 初始化碰墙次数为0
    hitWallCount = 0;
}

// 发射逻辑：从坦克中心位置出发，方向和坦克一致
void Bullet::fire(int cannonX, int cannonY, int tankDir) {
    this->x = cannonX;       // 直接用炮管出口的x（已居中炮弹）
    this->y = cannonY;       // 直接用炮管出口的y
    this->dir = tankDir;     // 继承坦克的方向
    this->isActive = true;
    this->hitWallCount = 0;
}
