#ifndef PVZWINDOW_H
#define PVZWINDOW_H

#include <QWidget>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QPushButton>
#include <QLabel>
#include <QTimer>
#include <QMouseEvent>
#include <QMovie>
#include <QVector>
#include "gameview.h"

enum class PlantType {
    None,
    Sunflower,
    Peashooter
};

struct GridCell {
    bool occupied = false;
    QGraphicsPixmapItem *plantItem = nullptr;
    PlantType type = PlantType::None;
};

class PvZWindow : public QWidget {
    Q_OBJECT

public:
    explicit PvZWindow(QWidget *parent = nullptr);
    ~PvZWindow() override;

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void closeEvent(QCloseEvent *event) override;   // ★ 新增

private:
    void initUI();
    void initGameScene();
    void initGameLoop();

    void startPlanting(PlantType type);
    void cancelPlanting();
    QPointF screenToGrid(const QPointF &scenePos);
    bool isValidGrid(int row, int col);
    void placePlant(int row, int col, PlantType type);
    void updatePreview(const QPointF &scenePos);

    // 界面组件
    QWidget         *titleBar;
    QLabel          *titleLabel;
    QPushButton     *btnClose;
    QGraphicsScene  *scene;
    GameView        *view;
    QPushButton     *btnSunflower;
    QPushButton     *btnPeashooter;
    QLabel          *sunLabel;

    // 窗口拖动
    bool   m_dragging = false;
    QPoint m_dragStart;
    QPoint m_windowStart;

    // 种植状态
    PlantType              m_plantingType = PlantType::None;
    QGraphicsPixmapItem   *m_previewItem = nullptr;
    int m_previewRow = -1;
    int m_previewCol = -1;

    // 格子
    GridCell m_grid[3][9];
    int m_sunCount = 150;

    // 动画
    QTimer *m_animTimer = nullptr;
    int m_animFrame = 0;
};

#endif // PVZWINDOW_H