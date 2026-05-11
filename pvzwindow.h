#ifndef PVZWINDOW_H
#define PVZWINDOW_H

#include <QWidget>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QPushButton>
#include <QLabel>
#include <QTimer>
#include <QMouseEvent>
#include <QCloseEvent>
#include <QResizeEvent>
#include <QVector>
#include <QPoint>
#include <QGraphicsSceneMouseEvent>

#include <functional>
#include <utility>

#include "gameview.h"

enum class PlantType {
    None,
    Sunflower,
    Peashooter
};

class SunItem : public QGraphicsPixmapItem {
public:
    using ClickHandler = std::function<void(SunItem*)>;

    explicit SunItem(const QPixmap &pixmap,
                     ClickHandler handler,
                     QGraphicsItem *parent = nullptr)
        : QGraphicsPixmapItem(pixmap, parent),
        m_handler(std::move(handler))
    {
        setAcceptedMouseButtons(Qt::LeftButton);
        setCursor(Qt::PointingHandCursor);
    }

    bool collecting = false;

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override {
        if (event->button() == Qt::LeftButton && !collecting) {
            collecting = true;
            event->accept();

            if (m_handler) {
                m_handler(this);
            }

            return;
        }

        QGraphicsPixmapItem::mousePressEvent(event);
    }

private:
    ClickHandler m_handler;
};

struct GridCell {
    bool occupied = false;
    QGraphicsPixmapItem *plantItem = nullptr;
    PlantType type = PlantType::None;
    QTimer *sunTimer = nullptr;
};

struct Zombie {
    QGraphicsPixmapItem *item = nullptr;
    int row = 0;
    int hp = 5;
    qreal speed = 0.12;
};

struct Bullet {
    QGraphicsPixmapItem *item = nullptr;
    int row = 0;
    qreal speed = 8.0;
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
    void closeEvent(QCloseEvent *event) override;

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

    void scheduleSunProduction(int row, int col);
    void createSunAtPlant(int row, int col);
    void collectSun(SunItem *sunItem);
    void updateSunLabel();

    // 僵尸与子弹系统
    void initZombieSystem();
    void spawnZombie();
    void updateZombiesAndBullets();
    void firePeashooters();

    bool hasZombieInRowAhead(int row, qreal plantX) const;
    void createBullet(int row, int col);

    void damageZombie(int zombieIndex);
    void removeZombie(int zombieIndex);
    void removeBullet(int bulletIndex);
    void clearZombiesAndBullets();

    // 关闭时统一清理
    void cleanupGameResources();

private:
    // UI
    QWidget         *titleBar = nullptr;
    QLabel          *titleLabel = nullptr;
    QPushButton     *btnClose = nullptr;
    QGraphicsScene  *scene = nullptr;
    GameView        *view = nullptr;
    QPushButton     *btnSunflower = nullptr;
    QPushButton     *btnPeashooter = nullptr;
    QLabel          *sunLabel = nullptr;

    // 窗口拖动
    bool   m_dragging = false;
    QPoint m_dragStart;
    QPoint m_windowStart;

    // 种植状态
    PlantType            m_plantingType = PlantType::None;
    QGraphicsPixmapItem *m_previewItem = nullptr;
    int m_previewRow = -1;
    int m_previewCol = -1;

    // 格子
    GridCell m_grid[3][9];
    int m_sunCount = 50;

    // 植物动画
    QTimer *m_animTimer = nullptr;
    int m_animFrame = 0;

    // 僵尸、子弹、阳光
    QVector<Zombie> m_zombies;
    QVector<Bullet> m_bullets;
    QVector<SunItem*> m_sunItems;

    // 计时器
    QTimer *m_zombieSpawnTimer = nullptr;
    QTimer *m_gameUpdateTimer = nullptr;
    QTimer *m_peaShootTimer = nullptr;

    // 关闭保护
    bool m_closing = false;
    bool m_cleaned = false;
};

#endif // PVZWINDOW_H