#ifndef MAP_H
#define MAP_H

#include <QRandomGenerator> // 用于随机选地图
#include <QVector>

class Map {
public:
    // 你原有的地图尺寸（20行20列，单元格30像素）
    static const int ROW = 20;
    static const int COL = 20;
    static const int CELL_SIZE = 30;
    // 地图网格状态定义
    static const int CELL_EMPTY = 0;        // 空地
    static const int CELL_OBSTACLE_PERM = 1; // 永久障碍（不可破坏，如地图边界）
    static const int CELL_OBSTACLE_BREAK = 2; // 可破坏障碍（被炮弹击中后变为空地）
    int map[ROW][COL];
    int currentMapIndex;

    // 构造函数：初始化地图+切换逻辑
    Map();

    // 随机选择下一个未玩过的地图（不重复）
    void selectNextRandomMap();
    // 按索引选地图
    void selectMapByIndex(int index);

private:
    // 存储5套20×20的迷宫地图
    static const int map1[ROW][COL];
    static const int map2[ROW][COL];
    static const int map3[ROW][COL];
    static const int map4[ROW][COL];
    static const int map5[ROW][COL];
    // 指向5套地图的指针数组
    const int (*allMaps[5])[COL] = {map1, map2, map3, map4, map5};
    // 记录已玩过的地图（0=未玩，1=已玩）
    int playedMaps[5] = {0};

    // 辅助函数：将选中的地图复制到当前map数组
    void copyMapToCurrent(const int srcMap[ROW][COL]);
};

#endif // MAP_H
