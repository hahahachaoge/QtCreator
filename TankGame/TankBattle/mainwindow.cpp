#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QPainter>
#include <QColor>
#include <QKeyEvent>
#include <QTimer>
#include <QDebug>
#include <QMessageBox>
#include <cmath>

// 构造函数：初始化所有变量+定时器
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , tank1(30, 30, 0)          // 红坦克初始位置
    , tank2(450, 450, 6)        // 绿坦克初始位置
    // 初始化所有按键状态为「松开」
    , keyW(false), keyS(false), keyA(false), keyD(false)
    , key1(false), key2(false), key3(false), key5(false)
    , keyQ(false), keyE(false), key4(false), key6(false)
    , moveTimer(nullptr)
    , bulletTimer(nullptr)
    , currentRound(1)  // 初始为第1局
    , redWins(0)       // 红方胜场初始为0
    , greenWins(0)     // 绿方胜场初始为0
    , debrisTimer(nullptr)
{
    ui->setupUi(this);

    // 窗口大小：游戏区高度 + 底部条高度
    int gameAreaWidth = Map::COL * Map::CELL_SIZE;
    int gameAreaHeight = Map::ROW * Map::CELL_SIZE;
    int bottomBarHeight = 60; // 底部条高度
    this->setFixedSize(gameAreaWidth, gameAreaHeight + bottomBarHeight);
    this->setWindowTitle("坦克对战");
    // 初始选择“第1局对应的地图”
    gameMap.selectMapByIndex(0);

    // 初始化定时器：每20ms更新一次坦克位置（50帧/秒）
    moveTimer = new QTimer(this);
    connect(moveTimer, &QTimer::timeout, this, &MainWindow::updateTankPosition);
    moveTimer->start(20);

    // 炮弹定时器（10ms，比坦克快，炮弹移动更流畅）
    bulletTimer = new QTimer(this);
    connect(bulletTimer, &QTimer::timeout, this, &MainWindow::updateBulletPosition);
    bulletTimer->start(10);

    // ========== 初始化碎片定时器 ==========
    debrisTimer = new QTimer(this);
    debrisTimer->setInterval(16); // 约60帧/秒，碎片运动更流畅
    connect(debrisTimer, &QTimer::timeout, this, &MainWindow::updateTankDebris);
    debrisTimer->start(); // 启动定时器

    // ========== 加载坦克图片 ==========
    // 加载红色坦克主图片
    if (!redTankPixmap.load(":/redTank.png")) {
        qDebug() << "红色坦克图片加载失败！请确认redTank.png在项目目录中";
    }
    // 加载绿色坦克主图片
    if (!greenTankPixmap.load(":/greenTank.png")) {
        qDebug() << "绿色坦克图片加载失败！请确认greenTank.png在项目目录中";
    }
    // 加载计分板小图标
    redTankScorePix.load(":/redTank_Score.png");
    greenTankScorePix.load(":/greenTank_Score.png");

    // ========== 初始化渐变定时器 ==========
    gradientTimer = new QTimer(this);
    gradientTimer->setInterval(16); // 约60帧/秒，渐变更流畅
    connect(gradientTimer, &QTimer::timeout, this, [=](){
        // 更新所有渐变障碍的透明度
        for (int i = 0; i < gradientBrokenObstacles.size(); ++i) {
            gradientBrokenObstacles[i].alpha -= 0.02; // 每次降低0.02，500ms后透明
            if (gradientBrokenObstacles[i].alpha <= 0.0) {
                gradientBrokenObstacles.removeAt(i); // 移除透明障碍
                i--; // 索引回退，避免漏检
            }
        }
        // 无渐变障碍时停止定时器
        if (gradientBrokenObstacles.isEmpty()) {
            gradientTimer->stop();
        }
        this->update(); // 刷新界面
    });
}

// 析构函数
MainWindow::~MainWindow()
{
    delete ui;
}

// 绘图事件：绘制地图+坦克+多发炮弹
void MainWindow::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // 1. 绘制地图背景
    painter.setBrush(QColor(255, 255, 255));
    painter.drawRect(0, 0, Map::COL*Map::CELL_SIZE, Map::ROW*Map::CELL_SIZE);

    // 2. 绘制网格线
    painter.setPen(QColor(200, 200, 200));
    for (int j = 0; j <= Map::COL; ++j) {
        int x = j * Map::CELL_SIZE;
        painter.drawLine(x, 0, x, Map::ROW*Map::CELL_SIZE);
    }
    for (int i = 0; i <= Map::ROW; ++i) {
        int y = i * Map::CELL_SIZE;
        painter.drawLine(0, y, Map::COL*Map::CELL_SIZE, y);
    }

    // 3. 绘制障碍：遍历Map类的二维静态数组map[ROW][COL]
    // 二维数组遍历：按行优先顺序遍历，符合网格地图的存储逻辑，时间复杂度O(ROW*COL)
    painter.setBrush(QColor(100, 100, 100));
    painter.setPen(QColor(80, 80, 80));
    for (int i = 0; i < Map::ROW; ++i) {
        for (int j = 0; j < Map::COL; ++j) {
            int x = j * Map::CELL_SIZE;
            int y = i * Map::CELL_SIZE;
            // 数据结构操作：二维数组下标访问，判断是否为障碍
            if (gameMap.map[i][j] == Map::CELL_OBSTACLE_PERM) {
                painter.drawRect(x, y, Map::CELL_SIZE, Map::CELL_SIZE);
            }
        }
    }
    for (int i = 0; i < Map::ROW; ++i) {
        for (int j = 0; j < Map::COL; ++j) {
            int x = j * Map::CELL_SIZE;
            int y = i * Map::CELL_SIZE;
            if (gameMap.map[i][j] == Map::CELL_OBSTACLE_BREAK) {
                // 可破坏障碍（2）：浅灰色（与永久障碍区分，直观可见）
                painter.setBrush(QColor(150, 150, 150));
                painter.drawRect(x, y, Map::CELL_SIZE, Map::CELL_SIZE);
            }
        }
    }

    // ========== 绘制渐变透明障碍 ==========
    if (!gradientBrokenObstacles.isEmpty()) {
        painter.setPen(Qt::NoPen); // 去掉边框，更细腻
        for (auto& gradObstacle : gradientBrokenObstacles) {
            // 计算像素坐标：列→x，行→y
            int x = gradObstacle.col * Map::CELL_SIZE;
            int y = gradObstacle.row * Map::CELL_SIZE;
            // 灰色渐变：从深灰（100,100,100）过渡到透明
            QColor gradientColor(100, 100, 100, gradObstacle.alpha * 255);
            painter.setBrush(gradientColor);
            painter.drawRect(x, y, Map::CELL_SIZE, Map::CELL_SIZE);
        }
    }

    // ========== 绘制障碍爆炸粒子 ==========
    painter.setPen(Qt::NoPen); // 粒子无边框
    for (int i = 0; i < obstacleExplosionList.size(); ++i) {
        const ObstacleExplosion &particle = obstacleExplosionList.at(i);
        QColor drawColor = particle.color;
        drawColor.setAlphaF(particle.alpha); // 设置透明度
        painter.setBrush(drawColor);
        // 绘制圆形粒子
        painter.drawEllipse(particle.x, particle.y, particle.size, particle.size);
    }

    // ========== 绘制红色坦克（用图片） ==========
    if (tank1.isAlive) { // 只有红坦克存活时，才绘制
        if (!redTankPixmap.isNull()) {
            QPixmap scaledRed = redTankPixmap.scaled(
                Tank::SIZE, Tank::SIZE,
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation
                );
            QTransform transform;
            transform.translate(scaledRed.width()/2, scaledRed.height()/2);
            transform.rotate(-tank1.dir * 45);
            transform.translate(-scaledRed.width()/2, -scaledRed.height()/2);
            QPixmap rotatedRed = scaledRed.transformed(transform, Qt::SmoothTransformation);
            painter.drawPixmap(tank1.x, tank1.y, rotatedRed);
        } else {
            painter.setBrush(QColor(255, 0, 0));
            painter.drawRect(tank1.x, tank1.y, Tank::SIZE, Tank::SIZE);
        }
    }

    // ========== 绘制绿色坦克（用图片） ==========
    if (tank2.isAlive) { // 只有绿坦克存活时，才绘制
        if (!greenTankPixmap.isNull()) {
            QPixmap scaledGreen = greenTankPixmap.scaled(
                Tank::SIZE, Tank::SIZE,
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation
                );
            QTransform transform;
            transform.translate(scaledGreen.width()/2, scaledGreen.height()/2);
            transform.rotate(-tank2.dir * 45);
            transform.translate(-scaledGreen.width()/2, -scaledGreen.height()/2);
            QPixmap rotatedGreen = scaledGreen.transformed(transform, Qt::SmoothTransformation);
            painter.drawPixmap(tank2.x, tank2.y, rotatedGreen);
        } else {
            painter.setBrush(QColor(0, 255, 0));
            painter.drawRect(tank2.x, tank2.y, Tank::SIZE, Tank::SIZE);
        }
    }

    // 绘制所有炮弹：遍历QList<Bullet>线性表
    // 线性表遍历：下标访问（O(1)），按顺序绘制每一枚有效炮弹，时间复杂度O(n)（n为炮弹数量）
    painter.setBrush(QColor(255, 255, 0)); // 红色坦克炮弹：黄色
    painter.setPen(QColor(200, 200, 0));
    for (int i = 0; i < tank1Bullets.size(); ++i) {
        const Bullet& b = tank1Bullets[i];
        if (b.isActive) {
            painter.drawEllipse(b.x, b.y, Bullet::SIZE, Bullet::SIZE);
        }
    }

    painter.setBrush(QColor(0, 0, 255));   // 绿色坦克炮弹：蓝色
    painter.setPen(QColor(0, 0, 200));
    for (int i = 0; i < tank2Bullets.size(); ++i) {
        const Bullet& b = tank2Bullets[i];
        if (b.isActive) {
            painter.drawEllipse(b.x, b.y, Bullet::SIZE, Bullet::SIZE);
        }
    }

    // ========== 底部计分板（协调间隔） ==========
    const int BOTTOM_BAR_HEIGHT = 60;
    const int TANK_ICON_WIDTH = 80;
    const int TEXT_SPACING = 10;

    // 灰色底部背景条
    painter.setBrush(QColor(180, 180, 180));
    painter.setPen(Qt::NoPen);
    painter.drawRect(0, Map::ROW*Map::CELL_SIZE, this->width(), BOTTOM_BAR_HEIGHT);

    // 红色坦克计分区
    int redTankX = 30;
    if (!redTankScorePix.isNull()) {
        QPixmap scaledRedScore = redTankScorePix.scaled(
            TANK_ICON_WIDTH, 40,
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            );
        painter.drawPixmap(redTankX, Map::ROW*Map::CELL_SIZE + 10, scaledRedScore);
    } else {
        painter.setBrush(QColor(255, 0, 0));
        painter.drawRect(redTankX, Map::ROW*Map::CELL_SIZE + 10, TANK_ICON_WIDTH, 40);
    }
    int redTextX = redTankX + TANK_ICON_WIDTH + TEXT_SPACING - 20;
    painter.setPen(QColor(0, 0, 0));
    painter.setFont(QFont("微软雅黑", 14, QFont::Bold));
    painter.drawText(redTextX, Map::ROW*Map::CELL_SIZE + 35, QString("%1").arg(redWins));

    // 绿色坦克计分区
    int greenTankX = this->width() - TANK_ICON_WIDTH - 20;
    if (!greenTankScorePix.isNull()) {
        QPixmap scaledGreenScore = greenTankScorePix.scaled(
            TANK_ICON_WIDTH, 40,
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            );
        painter.drawPixmap(greenTankX, Map::ROW*Map::CELL_SIZE + 10, scaledGreenScore);
    } else {
        painter.setBrush(QColor(0, 255, 0));
        painter.drawRect(greenTankX, Map::ROW*Map::CELL_SIZE + 10, TANK_ICON_WIDTH, 40);
    }
    QFontMetrics fm(painter.font());
    int greenTextWidth = fm.horizontalAdvance(QString("%1").arg(greenWins));
    int greenTextX = greenTankX - TEXT_SPACING - greenTextWidth - 5;
    painter.setPen(QColor(0, 0, 0));
    painter.setFont(QFont("微软雅黑", 14, QFont::Bold));
    painter.drawText(greenTextX, Map::ROW*Map::CELL_SIZE + 35, QString("%1").arg(greenWins));

    // 绘制红色坦克碎片
    painter.setPen(Qt::NoPen); // 碎片无边框，更细腻
    for (int i = 0; i < redDebrisList.size(); ++i) {
        const TankDebris &debris = redDebrisList.at(i); // at()返回const引用，避免容器分离
        QColor drawColor = debris.color;
        drawColor.setAlphaF(debris.alpha); // 设置透明度
        painter.setBrush(drawColor);
        // 绘制矩形碎片
        painter.drawRect(debris.x, debris.y, debris.width, debris.height);
    }

    // 绘制绿色坦克碎片
    for (int i = 0; i < greenDebrisList.size(); ++i) {
        const TankDebris &debris = greenDebrisList.at(i);
        QColor drawColor = debris.color;
        drawColor.setAlphaF(debris.alpha);
        painter.setBrush(drawColor);
        painter.drawRect(debris.x, debris.y, debris.width, debris.height);
    }

    QMainWindow::paintEvent(event);
}

// 按键按下事件
void MainWindow::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
        // 红坦克移动
    case Qt::Key_W: keyW = true; break;
    case Qt::Key_S: keyS = true; break;
    case Qt::Key_A: keyA = true; break;
    case Qt::Key_D: keyD = true; break;
    // 红坦克转向（Q左转45°，E右转45°）
    case Qt::Key_E:
        tank1.dir = (tank1.dir - 1 + 8) % 8;
        update();
        break;
    case Qt::Key_Q:
        tank1.dir = (tank1.dir + 1) % 8;
        update();
        break;
    // 红坦克发射炮弹：QList<Bullet>的动态添加操作（append）
    // 线性表操作：append() - 在表尾添加元素，平均时间复杂度O(1)（扩容时为O(n)），适合频繁添加元素的场景
    case Qt::Key_Space: {
        int tank1CenterX = tank1.x + Tank::SIZE / 2;
        int tank1CenterY = tank1.y + Tank::SIZE / 2;
        Bullet newBullet;
        newBullet.fire(
            tank1CenterX - Bullet::SIZE / 2 + 5,
            tank1CenterY - Bullet::SIZE / 2,
            tank1.dir-1
            );
        // 数据结构操作：QList.append() - 动态添加炮弹对象，线性表容量自动扩容
        tank1Bullets.append(newBullet);
        break;
    }

    // 绿坦克移动
    case Qt::Key_1: key1 = true; break;
    case Qt::Key_2: key2 = true; break;
    case Qt::Key_3: key3 = true; break;
    case Qt::Key_5: key5 = true; break;
    // 绿坦克转向
    case Qt::Key_6:
        tank2.dir = (tank2.dir - 1 + 8) % 8;
        update();
        break;
    case Qt::Key_4:
        tank2.dir = (tank2.dir + 1) % 8;
        update();
        break;
    // 绿坦克发射炮弹：QList<Bullet>的动态添加操作（append）
    case Qt::Key_0: {
        int tank2CenterX = tank2.x + Tank::SIZE / 2;
        int tank2CenterY = tank2.y + Tank::SIZE / 2;
        Bullet newBullet;
        newBullet.fire(
            tank2CenterX - Bullet::SIZE / 2 + 5,
            tank2CenterY - Bullet::SIZE / 2,
            tank2.dir-1
            );
        // 数据结构操作：QList.append() - 动态添加炮弹对象，线性表容量自动扩容
        tank2Bullets.append(newBullet);
        break;
    }

    default: break;
    }
}

// 按键松开事件
void MainWindow::keyReleaseEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_W: keyW = false; break;
    case Qt::Key_S: keyS = false; break;
    case Qt::Key_A: keyA = false; break;
    case Qt::Key_D: keyD = false; break;
    case Qt::Key_1: key1 = false; break;
    case Qt::Key_2: key2 = false; break;
    case Qt::Key_3: key3 = false; break;
    case Qt::Key_5: key5 = false; break;
    default: break;
    }
}

// 辅助函数：坦克碰撞检测（边界+障碍）
bool MainWindow::isTankCollide(int x, int y)
{
    // 1. 检测窗口边界
    if (x < 0 || x + Tank::SIZE > Map::COL * Map::CELL_SIZE ||
        y < 0 || y + Tank::SIZE > Map::ROW * Map::CELL_SIZE) {
        return true;
    }

    // 2. 检测地图障碍：使用Map类的二维静态数组map[i][j]（网格状数据结构）
    // 二维数组特性：1. 行+列索引直接映射地图的y+x坐标，结构规整；2. 随机访问（O(1)），快速获取格子状态
    // 坦克覆盖的格子：计算坦克左上角和右下角对应的网格索引，遍历检测是否存在障碍
    int gridX1 = x / Map::CELL_SIZE;
    int gridY1 = y / Map::CELL_SIZE;
    int gridX2 = (x + Tank::SIZE - 1) / Map::CELL_SIZE;  // 减1避免越界
    int gridY2 = (y + Tank::SIZE - 1) / Map::CELL_SIZE;

    for (int i = gridY1; i <= gridY2; ++i) {
        for (int j = gridX1; j <= gridX2; ++j) {
            // 同时判断1（永久障碍）和2（可破坏障碍）
            if (gameMap.map[i][j] == Map::CELL_OBSTACLE_PERM || gameMap.map[i][j] == Map::CELL_OBSTACLE_BREAK) {
                return true;
            }
        }
    }
    return false;
}

// 炮弹碰撞检测
bool MainWindow::isBulletCollide(int x, int y)
{
    int bulletLeft = x;
    int bulletRight = x + Bullet::SIZE;
    int bulletTop = y;
    int bulletBottom = y + Bullet::SIZE;

    // 边界碰撞
    if (bulletLeft < 0 || bulletRight > Map::COL * Map::CELL_SIZE ||
        bulletTop < 0 || bulletBottom > Map::ROW * Map::CELL_SIZE) {
        return true;
    }

    // 障碍碰撞：遍历二维数组map[i][j]，快速判断炮弹是否碰撞障碍
    int gridX1 = bulletLeft / Map::CELL_SIZE;
    int gridY1 = bulletTop / Map::CELL_SIZE;
    int gridX2 = (bulletRight - 1) / Map::CELL_SIZE;
    int gridY2 = (bulletBottom - 1) / Map::CELL_SIZE;

    for (int i = gridY1; i <= gridY2; ++i) {
        for (int j = gridX1; j <= gridX2; ++j) {
            if (i >= 0 && i < Map::ROW && j >= 0 && j < Map::COL) {
                // 永久障碍：炮弹失效，障碍不变
                if (gameMap.map[i][j] == Map::CELL_OBSTACLE_PERM) {
                    generateObstacleExplosion(j, i, true);// 标记为永久障碍
                    return true;
                }
                // 可破坏障碍：记录渐变信息+修改地图状态
                if (gameMap.map[i][j] == Map::CELL_OBSTACLE_BREAK) {
                    generateObstacleExplosion(j, i);
                    // 创建渐变障碍对象
                    GradientBrokenObstacle gradObstacle;
                    gradObstacle.row = i;
                    gradObstacle.col = j;
                    gradObstacle.alpha = 1.0; // 初始完全不透明
                    gradientBrokenObstacles.append(gradObstacle);

                    gameMap.map[i][j] = Map::CELL_EMPTY; // 障碍变为空地
                    brokenObstacleCount++; // 破坏计数+1
                    gradientTimer->start(); // 启动渐变定时器
                    this->update();
                    return true;
                }
            }
        }
    }

    return false;
}

// 更新坦克位置
void MainWindow::updateTankPosition()
{
    // 红坦克移动
    int tank1NewX = tank1.x;
    int tank1NewY = tank1.y;
    if (keyW) tank1NewY -= tank1.speed;
    if (keyS) tank1NewY += tank1.speed;
    if (keyA) tank1NewX -= tank1.speed;
    if (keyD) tank1NewX += tank1.speed;
    if (!isTankCollide(tank1NewX, tank1NewY)) {
        tank1.x = tank1NewX;
        tank1.y = tank1NewY;
    }

    // 绿坦克移动
    int tank2NewX = tank2.x;
    int tank2NewY = tank2.y;
    if (key1) tank2NewX -= tank2.speed;
    if (key2) tank2NewY += tank2.speed;
    if (key3) tank2NewX += tank2.speed;
    if (key5) tank2NewY -= tank2.speed;
    if (!isTankCollide(tank2NewX, tank2NewY)) {
        tank2.x = tank2NewX;
        tank2.y = tank2NewY;
    }

    update();
}

// 炮弹移动+反弹逻辑
void MainWindow::updateBulletPosition()
{
    // 红坦克炮弹处理：遍历QList<Bullet>线性表，更新每一枚炮弹状态
    for (int i = 0; i < tank1Bullets.size(); ++i) {
        Bullet& b = tank1Bullets[i];
        if (!b.isActive) continue;

        int oldX = b.x;
        int oldY = b.y;
        double angle = b.dir * (45) * M_PI / 180.0;
        int dx = b.speed * cos(angle);
        int dy = -b.speed * sin(angle);
        int newX = oldX + dx;
        int newY = oldY + dy;

        bool isHitWall = isBulletCollide(newX, newY);
        if (isHitWall) {
            b.hitWallCount++;
            if (b.hitWallCount >= Bullet::MAX_HIT_WALL) {
                b.isActive = false;
            } else {
                b.dir = (b.dir + 4) % 8;
                b.x = oldX;
                b.y = oldY;
            }
        } else {
            b.x = newX;
            b.y = newY;
        }

        // 击中绿坦克
        if (b.x + Bullet::SIZE > tank2.x && b.x < tank2.x + Tank::SIZE &&
            b.y + Bullet::SIZE > tank2.y && b.y < tank2.y + Tank::SIZE) {
            b.isActive = false;
            generateTankDebris(tank2.x, tank2.y, false); // false=绿色坦克
            tank2.isAlive = false;
            redWins++; // 红方赢下当前局，胜场+1
            showRoundOverTip(true); // 显示“本局结束”弹窗
        }
    }

    // 绿坦克炮弹处理：遍历QList<Bullet>线性表，更新每一枚炮弹状态
    for (int i = 0; i < tank2Bullets.size(); ++i) {
        Bullet& b = tank2Bullets[i];
        if (!b.isActive) continue;

        int oldX = b.x;
        int oldY = b.y;
        double angle = b.dir * 45 * M_PI / 180.0;
        int dx = b.speed * cos(angle);
        int dy = -b.speed * sin(angle);
        int newX = oldX + dx;
        int newY = oldY + dy;

        bool isHitWall = isBulletCollide(newX, newY);
        if (isHitWall) {
            b.hitWallCount++;
            if (b.hitWallCount >= Bullet::MAX_HIT_WALL) {
                b.isActive = false;
            } else {
                b.dir = (b.dir + 4) % 8;
                b.x = oldX;
                b.y = oldY;
            }
        } else {
            b.x = newX;
            b.y = newY;
        }

        // 击中红坦克
        if (b.x + Bullet::SIZE > tank1.x && b.x < tank1.x + Tank::SIZE &&
            b.y + Bullet::SIZE > tank1.y && b.y < tank1.y + Tank::SIZE) {
            b.isActive = false;
            generateTankDebris(tank1.x, tank1.y, true); // true=红色坦克
            tank1.isAlive = false;
            greenWins++; // 绿方赢下当前局，胜场+1
            showRoundOverTip(false);
        }
    }

    // 清理失效炮弹：QList的批量筛选删除操作（remove_if + erase）
    // 数据结构操作：1. remove_if - 筛选出失效炮弹（!b.isActive），时间复杂度O(n)
    //             2. erase - 删除筛选后的无效元素，释放内存，时间复杂度O(n)
    //             该组合是线性表批量删除指定条件元素的经典用法
    tank1Bullets.erase(std::remove_if(tank1Bullets.begin(), tank1Bullets.end(),
                                      [](const Bullet& b) { return !b.isActive; }),
                       tank1Bullets.end());
    tank2Bullets.erase(std::remove_if(tank2Bullets.begin(), tank2Bullets.end(),
                                      [](const Bullet& b) { return !b.isActive; }),
                       tank2Bullets.end());

    update();
}

// 更新碎片位置、透明度和生命周期
void MainWindow::updateTankDebris()
{
    // 更新红色坦克碎片
    for (int i = 0; i < redDebrisList.size(); ++i) {
        TankDebris &debris = redDebrisList[i];
        // 碎片移动
        debris.x += debris.dx;
        debris.y += debris.dy;
        // 生命周期递减
        debris.life--;
        // 透明度随生命周期衰减（线性渐变）
        debris.alpha = (double)debris.life / 50.0; // 50为最大生命周期
        // 生命周期结束，移除碎片
        if (debris.life <= 0) {
            redDebrisList.removeAt(i);
            i--; // 索引回退，避免漏检
        }
    }

    // 更新绿色坦克碎片（逻辑同红色）
    for (int i = 0; i < greenDebrisList.size(); ++i) {
        TankDebris &debris = greenDebrisList[i];
        debris.x += debris.dx;
        debris.y += debris.dy;
        debris.life--;
        debris.alpha = (double)debris.life / 50.0;
        if (debris.life <= 0) {
            greenDebrisList.removeAt(i);
            i--;
        }
    }

    // 更新障碍爆炸粒子状态
    updateObstacleExplosion();

    // 刷新界面，绘制最新碎片状态
    this->update();
}

// 生成障碍爆炸粒子：gridX/gridY为障碍网格坐标，isPermanent标记是否为永久障碍
void MainWindow::generateObstacleExplosion(int gridX, int gridY, bool isPermanent)
{
    // 1. 计算障碍格子的像素中心（转为粒子初始位置）
    int obstacleX = gridX * Map::CELL_SIZE + Map::CELL_SIZE / 2;
    int obstacleY = gridY * Map::CELL_SIZE + Map::CELL_SIZE / 2;

    // 2. 差异化粒子数量：普通墙（5-9个）< 可破坏墙（10-15个）
    int particleCount = isPermanent
                            ? QRandomGenerator::global()->bounded(5, 10)
                            : QRandomGenerator::global()->bounded(10, 16);

    for (int i = 0; i < particleCount; ++i) {
        ObstacleExplosion particle;
        // 粒子初始位置：障碍中心附近微小偏移（普通墙偏移更小）
        int offsetRange = isPermanent ? Map::CELL_SIZE/8 : Map::CELL_SIZE/4;
        particle.x = obstacleX + QRandomGenerator::global()->bounded(-offsetRange, offsetRange + 1);
        particle.y = obstacleY + QRandomGenerator::global()->bounded(-offsetRange, offsetRange + 1);

        // 3. 差异化扩散速度：普通墙（-1到1）< 可破坏墙（-2到2）
        particle.dx = isPermanent
                          ? QRandomGenerator::global()->bounded(-1, 2)
                          : QRandomGenerator::global()->bounded(-2, 3);
        particle.dy = isPermanent
                          ? QRandomGenerator::global()->bounded(-1, 2)
                          : QRandomGenerator::global()->bounded(-2, 3);

        // 4. 差异化粒子大小：普通墙（1-3像素）< 可破坏墙（2-5像素）
        particle.size = isPermanent
                            ? QRandomGenerator::global()->bounded(1, 4)
                            : QRandomGenerator::global()->bounded(2, 6);

        // 5. 差异化颜色：普通墙（浅灰色）vs 可破坏墙（浅灰色）
        int gray = isPermanent
                       ? QRandomGenerator::global()->bounded(150, 200)  // 浅灰：150-199
                       : QRandomGenerator::global()->bounded(100, 200); // 浅灰：100-199
        particle.color = QColor(gray, gray, gray);

        // 6. 差异化生命周期：普通墙（10-19帧）< 可破坏墙（15-25帧）
        particle.life = isPermanent
                            ? QRandomGenerator::global()->bounded(10, 20)
                            : QRandomGenerator::global()->bounded(15, 26);
        particle.alpha = 1.0; // 初始完全不透明

        // 添加到粒子列表
        obstacleExplosionList.append(particle);
    }
}

// 更新障碍爆炸粒子的位置、透明度和生命周期
void MainWindow::updateObstacleExplosion()
{
    for (int i = 0; i < obstacleExplosionList.size(); ++i) {
        ObstacleExplosion &particle = obstacleExplosionList[i];
        // 1. 粒子扩散移动
        particle.x += particle.dx;
        particle.y += particle.dy;
        // 2. 生命周期递减
        particle.life--;
        // 3. 透明度随生命周期线性衰减
        particle.alpha = (double)particle.life / 25.0; // 25为最大生命周期
        // 4. 生命周期结束，移除粒子
        if (particle.life <= 0) {
            obstacleExplosionList.removeAt(i);
            i--; // 索引回退，避免漏检
        }
    }
}

// 生成坦克碎片：tankX/tankY为坦克左上角坐标，isRedTank标记是否为红坦克
void MainWindow::generateTankDebris(int tankX, int tankY, bool isRedTank)
{
    // 清空原有碎片（避免叠加）
    if (isRedTank) {
        redDebrisList.clear();
    } else {
        greenDebrisList.clear();
    }

    // 生成20-30片碎片
    int debrisCount = QRandomGenerator::global()->bounded(20, 31);
    int tankCenterX = tankX + Tank::SIZE / 2;
    int tankCenterY = tankY + Tank::SIZE / 2;

    for (int i = 0; i < debrisCount; ++i) {
        TankDebris debris;
        // 碎片初始位置：坦克中心附近随机偏移
        debris.x = tankCenterX + QRandomGenerator::global()->bounded(-Tank::SIZE/2, Tank::SIZE/2 + 1);
        debris.y = tankCenterY + QRandomGenerator::global()->bounded(-Tank::SIZE/2, Tank::SIZE/2 + 1);
        // 碎片大小：3-8像素随机
        debris.width = QRandomGenerator::global()->bounded(3, 9);
        debris.height = QRandomGenerator::global()->bounded(3, 9);
        // 碎片运动方向：随机扩散（-3到3像素/帧）
        debris.dx = QRandomGenerator::global()->bounded(-3, 4);
        debris.dy = QRandomGenerator::global()->bounded(-3, 4);
        // 碎片颜色：红/绿系渐变（增加层次感）
        if (isRedTank) {
            int red = QRandomGenerator::global()->bounded(180, 256);
            int green = QRandomGenerator::global()->bounded(0, 80);
            int blue = QRandomGenerator::global()->bounded(0, 80);
            debris.color = QColor(red, green, blue);
        } else {
            int red = QRandomGenerator::global()->bounded(0, 80);
            int green = QRandomGenerator::global()->bounded(180, 256);
            int blue = QRandomGenerator::global()->bounded(0, 80);
            debris.color = QColor(red, green, blue);
        }
        // 碎片初始状态：完全不透明，生命周期30-50帧
        debris.alpha = 1.0;
        debris.life = QRandomGenerator::global()->bounded(30, 51);
        // 添加到对应碎片列表
        if (isRedTank) {
            redDebrisList.append(debris);
        } else {
            greenDebrisList.append(debris);
        }
    }
}

// 本局结束弹窗
void MainWindow::showRoundOverTip(bool isRedWin) {
    // 显示“本局结束”弹窗
    QMessageBox roundMsg;
    roundMsg.setWindowTitle(QString("第%1局结束").arg(currentRound));

    QFont tipFont;
    tipFont.setFamily("微软雅黑"); // 选择系统常用字体
    tipFont.setPointSize(13);     // 字体大小
    roundMsg.setFont(tipFont);    // 将字体应用到弹窗

    if (isRedWin) {
        roundMsg.setText(QString("第%1局：红色坦克获胜！\n当前比分：红%2 - 绿%3").arg(currentRound).arg(redWins).arg(greenWins));
    } else {
        roundMsg.setText(QString("第%1局：绿色坦克获胜！\n当前比分：红%2 - 绿%3").arg(currentRound).arg(redWins).arg(greenWins));
    }
    roundMsg.setIcon(QMessageBox::Information);
    roundMsg.exec();

    // 判断是否达成“五局三胜”
    if (redWins >= 3 || greenWins >= 3) {
        showFinalWinTip(isRedWin); // 显示最终胜利弹窗
        return;
    }

    // 判断是否打满5局
    if (currentRound >= 5) {
        QMessageBox finalMsg;
        finalMsg.setWindowTitle("五局战平");
        finalMsg.setText(QString("5局全部结束！最终比分：红%1 - 绿%2").arg(redWins).arg(greenWins));
        finalMsg.exec();
        this->close(); // 关闭主窗口
        return;
    }

    // 进入下一局：局数+1，切换对应地图
    currentRound++;
    gameMap.selectMapByIndex(currentRound - 1); // 地图索引=局数-1
    resetRound(); // 重置本局状态（坦克复位、清空炮弹）
}

// 最终胜利弹窗
void MainWindow::showFinalWinTip(bool isRedWin) {
    QMessageBox finalMsg;
    finalMsg.setWindowTitle("五局三胜！");

    // ========== 设置微软雅黑14号加粗字体 ==========
    QFont winFont;
    winFont.setFamily("微软雅黑"); // 字体家族
    winFont.setPointSize(14);     // 14号字体
    finalMsg.setFont(winFont);    // 应用字体

    if (isRedWin) {
        finalMsg.setText(QString("红色坦克以%1:%2获胜！").arg(redWins).arg(greenWins));
        // 仅保留颜色样式，去掉原有字体大小设置
        finalMsg.setStyleSheet("color: red;");
    } else {
        finalMsg.setText(QString("绿色坦克以%1:%2获胜！").arg(greenWins).arg(redWins));
        // 仅保留颜色样式，去掉原有字体大小设置
        finalMsg.setStyleSheet("color: green;");
    }
    finalMsg.setIcon(QMessageBox::Warning);
    finalMsg.exec();

    this->close(); // 关闭主窗口，程序随之退出
}

// 重置本局状态（坦克复位、清空炮弹）
void MainWindow::resetRound() {
    // 根据当前局数，设置对应地图的坦克初始位置
    switch (currentRound) {
        case 1: // 第1局→地图1
            tank1.x = 30;  tank1.y = 120; tank1.dir = 0;
            tank2.x = 90;  tank2.y = 30;  tank2.dir = 6;
            break;
        case 2: // 第2局→地图2
            tank1.x = 30;  tank1.y = 520; tank1.dir = 0;
            tank2.x = 520; tank2.y = 30;  tank2.dir = 6;
            break;
        case 3: // 第3局→地图3
            tank1.x = 60;  tank1.y = 30;  tank1.dir = 0;
            tank2.x = 270; tank2.y = 270; tank2.dir = 6;
            break;
        case 4: // 第4局→地图4
            tank1.x = 510; tank1.y = 240; tank1.dir = 0;
            tank2.x = 510; tank2.y = 480; tank2.dir = 6;
            break;
        case 5: // 第5局→地图5
            tank1.x = 150; tank1.y = 520; tank1.dir = 0;
            tank2.x = 30;  tank2.y = 520; tank2.dir = 6;
            break;
    }

    // 恢复坦克存活状态
    tank1.isAlive = true;
    tank2.isAlive = true;

    // 数据结构操作：QList.clear() - 清空线性表所有元素，释放内存，时间复杂度O(n)
    tank1Bullets.clear();
    tank2Bullets.clear();

    // 清空碎片列表
    redDebrisList.clear();
    greenDebrisList.clear();

    // 清空障碍爆炸粒子列表
    obstacleExplosionList.clear();

    // 每局重置渐变障碍相关内容
    brokenObstacleCount = 0; // 重置“本局破坏障碍数量”的计数
    gradientBrokenObstacles.clear(); // 清空上一局的渐变障碍列表（避免残留）
    gradientTimer->stop(); // 停止上一局的渐变定时器（避免继续执行）

    this->repaint();
}
