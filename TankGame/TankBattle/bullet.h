#ifndef BULLET_H
#define BULLET_H

// 提前声明Tank类
class Tank;

class Bullet {
public:
    // 炮弹大小
    static const int SIZE = 7;
    // 最大碰墙次数（3次）
    static const int MAX_HIT_WALL = 3;
    // 坐标（像素）
    int x;
    int y;
    // 方向（和坦克一致：0-3）
    int dir;
    // 移动速度
    int speed;
    // 是否活跃（true=在屏幕上，false=已消失）
    bool isActive;
    // 碰墙次数
    int hitWallCount;

    // 构造函数：初始化炮弹为“不活跃”
    Bullet();
    // 发射炮弹：从坦克位置出发
    void fire(int tankX, int tankY, int tankDir);
};

#endif // BULLET_H
