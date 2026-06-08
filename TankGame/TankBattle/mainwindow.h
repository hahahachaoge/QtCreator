#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QKeyEvent>
#include <QList>  // 引入QList容器头文件：QList是Qt实现的动态线性表（顺序表），对应数据结构中的“线性表”
#include <QMessageBox>
#include <QTimer>
#include <QPair>
#include <QRandomGenerator>
#include "map.h"
#include "tank.h"
#include "bullet.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

// 定义碎片结构体
struct TankDebris {
    int x;          // 碎片x坐标
    int y;          // 碎片y坐标
    int width;      // 碎片宽度
    int height;     // 碎片高度
    int dx;         // x方向速度（正负控制左右）
    int dy;         // y方向速度（正负控制上下）
    QColor color;   // 碎片颜色
    double alpha;   // 透明度（0.0-1.0，控制渐变消失）
    int life;       // 生命周期（帧数，控制存在时间）
};

// 障碍爆炸粒子结构体（小范围特效）
struct ObstacleExplosion {
    int x;          // 粒子x坐标
    int y;          // 粒子y坐标
    int dx;         // x方向扩散速度
    int dy;         // y方向扩散速度
    int size;       // 粒子大小（圆形/方形）
    QColor color;   // 粒子颜色（灰色系，贴合障碍）
    double alpha;   // 透明度（0.0-1.0）
    int life;       // 生命周期（帧数，控制消失时间）
};

// ========== 渐变障碍结构体 ==========
struct GradientBrokenObstacle {
    int row;    // 地图行坐标（对应y轴）
    int col;    // 地图列坐标（对应x轴）
    qreal alpha; // 透明度（1.0=完全不透明，0.0=完全透明）
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;

private slots:
    void updateTankPosition();// 定时器槽函数：定时检测按键状态，更新坦克位置
    void updateBulletPosition();// 炮弹移动+反弹

private:
    Ui::MainWindow *ui;
    Map gameMap;
    Tank tank1;
    Tank tank2;
    QPixmap redTankPixmap;   // 红色坦克图片
    QPixmap greenTankPixmap; // 绿色坦克图片
    QPixmap redTankScorePix; // 红色坦克计分板小图标
    QPixmap greenTankScorePix; // 绿色坦克计分板小图标

    // 按键状态：true=按下，false=松开
    bool keyW, keyS, keyA, keyD;       // 红坦克按键
    bool key1, key2, key3, key5;       // 绿坦克按键
    bool keyQ, keyE, key4, key6;       // 炮管转向按键

    QTimer *moveTimer; // 移动定时器（每20ms检测一次按键）
    QTimer *bulletTimer; // 炮弹定时器（更快，10ms/帧）

    // 碎片列表（红/绿坦克碎片）
    QList<TankDebris> redDebrisList;
    QList<TankDebris> greenDebrisList;
    // 碎片更新定时器（控制碎片运动和消失）
    QTimer *debrisTimer;
    // 障碍爆炸粒子列表
    QList<ObstacleExplosion> obstacleExplosionList;


    // ========== 渐变相关变量 ==========
    QList<GradientBrokenObstacle> gradientBrokenObstacles; // 存储渐变障碍
    QTimer *gradientTimer; // 控制渐变进度的定时器

    // 五局三胜相关
    int currentRound; // 当前局数（1-5，对应5张地图）
    int redWins;      // 红方胜场数
    int greenWins;    // 绿方胜场数
    int brokenObstacleCount; // 每局破坏障碍计数

    /*
    数据结构：QList<Bullet> - 动态线性表（顺序表）
    特性：1. 动态扩容/缩容，支持元素的快速增删；2. 下标随机访问（O(1)时间复杂度）；3. 底层基于数组实现，内存连续
    作用：存储坦克发射的多发炮弹，炮弹数量随发射/碰撞动态变化，完美适配QList的动态特性
    */
    QList<Bullet> tank1Bullets; // 红坦克的所有炮弹（线性表存储同类型动态对象）
    QList<Bullet> tank2Bullets; // 绿坦克的所有炮弹（线性表存储同类型动态对象）

    // ========== 第一步：辅助碰撞检测函数（基础工具函数） ==========
    bool isTankCollide(int x, int y);
    bool isBulletCollide(int x, int y ); // 炮弹碰撞检测

    // ========== 第二步：特效相关函数（生成→更新，先坦克碎片，后障碍粒子） ==========
    void generateTankDebris(int tankX, int tankY, bool isRedTank); // 生成坦克碎片
    void updateTankDebris(); // 更新碎片状态
    void generateObstacleExplosion(int gridX, int gridY, bool isPermanent = false); // 生成障碍爆炸粒子
    void updateObstacleExplosion(); // 更新障碍爆炸粒子状态

    // ========== 第三步：业务弹窗函数（提示逻辑，先本局结束，后最终获胜） ==========
    void showRoundOverTip(bool isRedWin);
    void showFinalWinTip(bool isRedWin);

    // ========== 第四步：状态重置函数（局结束收尾逻辑） ==========
    void resetRound();
};

#endif // MAINWINDOW_H
