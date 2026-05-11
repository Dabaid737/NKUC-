#include "pvzwindow.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGraphicsPixmapItem>
#include <QPen>
#include <QBrush>
#include <QFont>
#include <QApplication>
#include <QCloseEvent>
#include <QDebug>
#include <QRandomGenerator>
#include <QImageReader>
#include <QImage>
#include <QPainter>

// 资源路径，根据你的 resource.qrc 调整
static const QString kSunImagePath = ":/Sun.png";
static const QString kZombieImagePath = ":/Zombie.png";
static const QString kPeaBulletImagePath = ":/PeaBullet.png";

PvZWindow::PvZWindow(QWidget *parent)
    : QWidget(parent)
{
    setWindowFlags(Qt::FramelessWindowHint);

    // 关闭窗口时由 Qt 自动销毁对象
    // 不要在 closeEvent 里 deleteLater()
    setAttribute(Qt::WA_DeleteOnClose, true);

    setAutoFillBackground(true);

    QPalette p;
    p.setColor(QPalette::Window, QColor("#2d2d2d"));
    setPalette(p);

    initUI();
    initGameScene();
    initGameLoop();
    initZombieSystem();
}

PvZWindow::~PvZWindow() {
    cleanupGameResources();
}

void PvZWindow::closeEvent(QCloseEvent *event) {
    m_closing = true;
    cleanupGameResources();
    event->accept();
}

// ==================== UI 初始化 ====================

void PvZWindow::initUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // ---- 标题栏 ----
    titleBar = new QWidget(this);
    titleBar->setFixedHeight(30);
    titleBar->setStyleSheet("background: #1a1a2e;");

    QHBoxLayout *titleLayout = new QHBoxLayout(titleBar);
    titleLayout->setContentsMargins(8, 0, 5, 0);

    titleLabel = new QLabel("植物大战僵尸", titleBar);
    titleLabel->setStyleSheet("color: white; font-size: 13px; font-weight: bold;");
    titleLayout->addWidget(titleLabel);
    titleLayout->addStretch();

    btnClose = new QPushButton("✕", titleBar);
    btnClose->setFixedSize(24, 24);
    btnClose->setStyleSheet(
        "QPushButton { background: #c0392b; color: white; border-radius: 12px; "
        "font-weight: bold; }"
        "QPushButton:hover { background: #e74c3c; }"
        );
    connect(btnClose, &QPushButton::clicked, this, &QWidget::close);
    titleLayout->addWidget(btnClose);

    mainLayout->addWidget(titleBar);

    // ---- 顶部信息栏 ----
    QWidget *topBar = new QWidget(this);
    topBar->setFixedHeight(36);
    topBar->setStyleSheet("background: #34495e;");

    QHBoxLayout *topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(10, 0, 10, 0);

    sunLabel = new QLabel(QString("☀️ 阳光: %1").arg(m_sunCount), topBar);
    sunLabel->setStyleSheet("color: #FFD700; font-size: 15px; font-weight: bold;");
    topLayout->addWidget(sunLabel);
    topLayout->addStretch();

    mainLayout->addWidget(topBar);

    // ---- 游戏画面 ----
    view = new GameView(this);
    view->setFixedHeight(380);
    view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view->setRenderHint(QPainter::SmoothPixmapTransform);
    view->setAutoFillBackground(false);
    view->setStyleSheet("border: none;");
    mainLayout->addWidget(view);

    // ---- 底部工具栏 ----
    QWidget *toolBar = new QWidget(this);
    toolBar->setFixedHeight(60);
    toolBar->setStyleSheet("background: #2c3e50;");

    QHBoxLayout *toolLayout = new QHBoxLayout(toolBar);
    toolLayout->setContentsMargins(10, 5, 10, 5);

    btnSunflower = new QPushButton("🌻 向日葵\n50 阳光", toolBar);
    btnSunflower->setFixedSize(100, 48);
    btnSunflower->setStyleSheet(
        "QPushButton { background: #5a8a3c; color: white; font-size: 11px; "
        "border-radius: 5px; border: 2px solid #3a6a2c; }"
        "QPushButton:hover { background: #7aaa5c; }"
        );

    btnPeashooter = new QPushButton("🌱 豌豆射手\n100 阳光", toolBar);
    btnPeashooter->setFixedSize(100, 48);
    btnPeashooter->setStyleSheet(
        "QPushButton { background: #3c7a5a; color: white; font-size: 11px; "
        "border-radius: 5px; border: 2px solid #2c5a4a; }"
        "QPushButton:hover { background: #5c9a7a; }"
        );

    toolLayout->addWidget(btnSunflower);
    toolLayout->addWidget(btnPeashooter);
    toolLayout->addStretch();

    QLabel *infoLabel = new QLabel("点击植物 → 移到草地 → 点击放置，右键取消", toolBar);
    infoLabel->setStyleSheet("color: #95a5a6; font-size: 12px;");
    toolLayout->addWidget(infoLabel);

    mainLayout->addWidget(toolBar);

    // ---- 按钮事件 ----
    connect(btnSunflower, &QPushButton::clicked, this, [this]() {
        if (m_closing) return;

        if (m_plantingType == PlantType::Sunflower) {
            cancelPlanting();
        } else {
            startPlanting(PlantType::Sunflower);
        }
    });

    connect(btnPeashooter, &QPushButton::clicked, this, [this]() {
        if (m_closing) return;

        if (m_plantingType == PlantType::Peashooter) {
            cancelPlanting();
        } else {
            startPlanting(PlantType::Peashooter);
        }
    });

    // ---- GameView 鼠标信号 ----
    connect(view, &GameView::mousePressedOnScene,
            this,
            [this](QPointF pos, Qt::MouseButton btn) {
                if (m_closing) return;

                if (btn == Qt::RightButton) {
                    cancelPlanting();
                    return;
                }

                if (m_plantingType == PlantType::None) {
                    return;
                }

                if (btn != Qt::LeftButton) {
                    return;
                }

                QPointF grid = screenToGrid(pos);
                int row = static_cast<int>(grid.x());
                int col = static_cast<int>(grid.y());

                if (!isValidGrid(row, col)) {
                    return;
                }

                int cost = (m_plantingType == PlantType::Sunflower) ? 50 : 100;

                if (m_sunCount < cost) {
                    qDebug() << "阳光不足";
                    return;
                }

                placePlant(row, col, m_plantingType);
            });

    connect(view, &GameView::mouseMovedOnScene,
            this,
            [this](QPointF pos) {
                if (m_closing) return;
                updatePreview(pos);
            });
}

void PvZWindow::initGameScene() {
    scene = new QGraphicsScene(this);
    scene->setSceneRect(0, 0, 820, 360);
    scene->setBackgroundBrush(QBrush(QColor("#3d7a33")));

    QColor grassColors[3] = {
        QColor("#4a8c3f"),
        QColor("#5a9c4f"),
        QColor("#4a8c3f")
    };

    for (int row = 0; row < 3; ++row) {
        scene->addRect(
            0,
            row * 120,
            820,
            120,
            QPen(Qt::NoPen),
            QBrush(grassColors[row])
            );
    }

    QPen gridPen(QColor(255, 255, 255, 50));

    for (int col = 0; col <= 9; ++col) {
        scene->addLine(col * 80 + 100, 0, col * 80 + 100, 360, gridPen);
    }

    for (int row = 0; row <= 3; ++row) {
        scene->addLine(100, row * 120, 820, row * 120, gridPen);
    }

    // 左侧泥土区域
    scene->addRect(0, 0, 100, 360, QPen(Qt::NoPen), QBrush(QColor("#8B4513")));
    scene->addRect(0, 0, 100, 12,  QPen(Qt::NoPen), QBrush(QColor("#A0522D")));

    view->setScene(scene);
}

// ==================== 植物动画 ====================

void PvZWindow::initGameLoop() {
    QVector<QPixmap> sunFrames;
    QImageReader sunReader(":/Sunflower.gif");

    while (sunReader.canRead()) {
        QImage img = sunReader.read();
        if (!img.isNull()) {
            sunFrames.append(QPixmap::fromImage(img));
        }
    }

    int sunFrameCount = sunFrames.size();

    if (sunFrameCount > 0) {
        qDebug() << "向日葵帧数:" << sunFrameCount;
    } else {
        qDebug() << "Sunflower.gif 未找到或无法读取，向日葵无动画";
    }

    QVector<QPixmap> peaFrames;
    QImageReader peaReader(":/Peashooter.gif");

    while (peaReader.canRead()) {
        QImage img = peaReader.read();
        if (!img.isNull()) {
            peaFrames.append(QPixmap::fromImage(img));
        }
    }

    int peaFrameCount = peaFrames.size();

    if (peaFrameCount > 0) {
        qDebug() << "豌豆射手帧数:" << peaFrameCount;
    } else {
        qDebug() << "Peashooter.gif 未找到或无法读取，豌豆射手无动画";
    }

    if (sunFrameCount == 0 && peaFrameCount == 0) {
        qDebug() << "无动画文件，跳过植物动画计时器";
        return;
    }

    m_animTimer = new QTimer(this);

    connect(m_animTimer, &QTimer::timeout,
            this,
            [this, sunFrames, sunFrameCount, peaFrames, peaFrameCount]() {
                if (m_closing) return;

                m_animFrame++;

                for (int r = 0; r < 3; ++r) {
                    for (int c = 0; c < 9; ++c) {
                        GridCell &cell = m_grid[r][c];

                        if (!cell.occupied || !cell.plantItem) {
                            continue;
                        }

                        if (cell.type == PlantType::Sunflower && sunFrameCount > 0) {
                            int frame = m_animFrame % sunFrameCount;
                            cell.plantItem->setPixmap(
                                sunFrames[frame].scaled(
                                    70,
                                    100,
                                    Qt::KeepAspectRatio,
                                    Qt::SmoothTransformation
                                    )
                                );
                        }

                        if (cell.type == PlantType::Peashooter && peaFrameCount > 0) {
                            int frame = m_animFrame % peaFrameCount;
                            cell.plantItem->setPixmap(
                                peaFrames[frame].scaled(
                                    70,
                                    100,
                                    Qt::KeepAspectRatio,
                                    Qt::SmoothTransformation
                                    )
                                );
                        }
                    }
                }
            });

    m_animTimer->start(200);
}

// ==================== 种植系统 ====================

void PvZWindow::startPlanting(PlantType type) {
    if (m_closing || !scene || !view) {
        return;
    }

    m_plantingType = type;

    QString highlight =
        "QPushButton { background: #f39c12; color: white; font-size: 11px; "
        "border-radius: 5px; border: 3px solid #e67e22; }"
        "QPushButton:hover { background: #f1c40f; }";

    QString normalSun =
        "QPushButton { background: #5a8a3c; color: white; font-size: 11px; "
        "border-radius: 5px; border: 2px solid #3a6a2c; }"
        "QPushButton:hover { background: #7aaa5c; }";

    QString normalPea =
        "QPushButton { background: #3c7a5a; color: white; font-size: 11px; "
        "border-radius: 5px; border: 2px solid #2c5a4a; }"
        "QPushButton:hover { background: #5c9a7a; }";

    if (btnSunflower) {
        btnSunflower->setStyleSheet(type == PlantType::Sunflower ? highlight : normalSun);
    }

    if (btnPeashooter) {
        btnPeashooter->setStyleSheet(type == PlantType::Peashooter ? highlight : normalPea);
    }

    if (!m_previewItem) {
        m_previewItem = scene->addPixmap(QPixmap());
        m_previewItem->setOpacity(0.6);
        m_previewItem->setZValue(100);
    }

    QPixmap previewPix(type == PlantType::Sunflower ? ":/Sunflower.gif" : ":/Peashooter.gif");

    m_previewItem->setPixmap(
        previewPix.scaled(
            70,
            100,
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            )
        );

    m_previewItem->setVisible(false);
    view->setCursor(Qt::CrossCursor);
}

void PvZWindow::cancelPlanting() {
    m_plantingType = PlantType::None;
    m_previewRow = -1;
    m_previewCol = -1;

    if (m_previewItem) {
        m_previewItem->setVisible(false);
    }

    if (btnSunflower) {
        btnSunflower->setStyleSheet(
            "QPushButton { background: #5a8a3c; color: white; font-size: 11px; "
            "border-radius: 5px; border: 2px solid #3a6a2c; }"
            "QPushButton:hover { background: #7aaa5c; }"
            );
    }

    if (btnPeashooter) {
        btnPeashooter->setStyleSheet(
            "QPushButton { background: #3c7a5a; color: white; font-size: 11px; "
            "border-radius: 5px; border: 2px solid #2c5a4a; }"
            "QPushButton:hover { background: #5c9a7a; }"
            );
    }

    if (view) {
        view->setCursor(Qt::ArrowCursor);
    }
}

QPointF PvZWindow::screenToGrid(const QPointF &scenePos) {
    // 左侧泥土区不允许种植
    if (scenePos.x() < 100 || scenePos.x() >= 820 ||
        scenePos.y() < 0   || scenePos.y() >= 360) {
        return QPointF(-1, -1);
    }

    int col = static_cast<int>((scenePos.x() - 100) / 80);
    int row = static_cast<int>(scenePos.y() / 120);

    return QPointF(row, col);
}

bool PvZWindow::isValidGrid(int row, int col) {
    return row >= 0 &&
           row < 3 &&
           col >= 0 &&
           col < 9 &&
           !m_grid[row][col].occupied;
}

void PvZWindow::placePlant(int row, int col, PlantType type) {
    if (m_closing || !scene) {
        return;
    }

    if (!isValidGrid(row, col)) {
        return;
    }

    int cost = (type == PlantType::Sunflower) ? 50 : 100;

    if (m_sunCount < cost) {
        return;
    }

    m_sunCount -= cost;
    updateSunLabel();

    qreal centerX = 100 + col * 80 + 40;
    qreal centerY = row * 120 + 60;

    QString plantPath = (type == PlantType::Sunflower)
                            ? ":/Sunflower.gif"
                            : ":/Peashooter.gif";

    QPixmap plantPix(plantPath);

    QGraphicsPixmapItem *plantItem = scene->addPixmap(
        plantPix.scaled(
            70,
            100,
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            )
        );

    plantItem->setPos(
        centerX - plantItem->boundingRect().width() / 2.0,
        centerY - plantItem->boundingRect().height() / 2.0
        );

    plantItem->setZValue(5);

    m_grid[row][col].occupied = true;
    m_grid[row][col].plantItem = plantItem;
    m_grid[row][col].type = type;

    if (type == PlantType::Sunflower) {
        scheduleSunProduction(row, col);
    }

    cancelPlanting();
}

void PvZWindow::updatePreview(const QPointF &scenePos) {
    if (m_closing ||
        m_plantingType == PlantType::None ||
        !m_previewItem) {
        return;
    }

    QPointF grid = screenToGrid(scenePos);
    int row = static_cast<int>(grid.x());
    int col = static_cast<int>(grid.y());

    if (row == m_previewRow && col == m_previewCol) {
        return;
    }

    m_previewRow = row;
    m_previewCol = col;

    if (isValidGrid(row, col)) {
        qreal centerX = 100 + col * 80 + 40;
        qreal centerY = row * 120 + 60;

        m_previewItem->setPos(
            centerX - m_previewItem->boundingRect().width() / 2.0,
            centerY - m_previewItem->boundingRect().height() / 2.0
            );

        m_previewItem->setVisible(true);
    } else {
        m_previewItem->setVisible(false);
    }
}

// ==================== 阳光系统 ====================

void PvZWindow::scheduleSunProduction(int row, int col) {
    if (m_closing) {
        return;
    }

    if (row < 0 || row >= 3 || col < 0 || col >= 9) {
        return;
    }

    GridCell &cell = m_grid[row][col];

    if (!cell.occupied || cell.type != PlantType::Sunflower) {
        return;
    }

    if (!cell.sunTimer) {
        cell.sunTimer = new QTimer(this);
        cell.sunTimer->setSingleShot(true);

        connect(cell.sunTimer, &QTimer::timeout,
                this,
                [this, row, col]() {
                    if (m_closing) {
                        return;
                    }

                    if (row < 0 || row >= 3 || col < 0 || col >= 9) {
                        return;
                    }

                    GridCell &cell = m_grid[row][col];

                    if (!cell.occupied || cell.type != PlantType::Sunflower) {
                        return;
                    }

                    createSunAtPlant(row, col);
                    scheduleSunProduction(row, col);
                });
    }

    // 10~20 秒生产一个阳光
    int interval = 10000 + QRandomGenerator::global()->bounded(10001);
    cell.sunTimer->start(interval);

    qDebug() << "向日葵将在" << interval / 1000.0 << "秒后生产阳光";
}

void PvZWindow::createSunAtPlant(int row, int col) {
    if (m_closing || !scene) {
        return;
    }

    QPixmap sunPixmap(kSunImagePath);

    if (sunPixmap.isNull()) {
        qDebug() << "阳光图片加载失败，请检查资源路径:" << kSunImagePath;
        return;
    }

    QPixmap scaledSun = sunPixmap.scaled(
        45,
        45,
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation
        );

    SunItem *sunItem = new SunItem(scaledSun, [this](SunItem *item) {
        collectSun(item);
    });

    scene->addItem(sunItem);
    m_sunItems.append(sunItem);

    qreal centerX = 100 + col * 80 + 40;
    qreal centerY = row * 120 + 35;

    sunItem->setPos(
        centerX - sunItem->boundingRect().width() / 2.0,
        centerY - sunItem->boundingRect().height() / 2.0
        );

    sunItem->setZValue(80);
}

void PvZWindow::collectSun(SunItem *sunItem) {
    if (m_closing || !sunItem || !scene) {
        return;
    }

    m_sunItems.removeOne(sunItem);
    scene->removeItem(sunItem);
    delete sunItem;

    m_sunCount += 25;
    updateSunLabel();
}

void PvZWindow::updateSunLabel() {
    if (sunLabel) {
        sunLabel->setText(QString("☀️ 阳光: %1").arg(m_sunCount));
    }
}

// ==================== 僵尸与子弹系统 ====================

void PvZWindow::initZombieSystem() {
    // 僵尸刷新计时器
    m_zombieSpawnTimer = new QTimer(this);
    m_zombieSpawnTimer->setSingleShot(true);

    connect(m_zombieSpawnTimer, &QTimer::timeout,
            this,
            [this]() {
                if (m_closing) {
                    return;
                }

                spawnZombie();

                // 后续每 18~28 秒刷新一只，避免太快
                int nextInterval = 8000 + QRandomGenerator::global()->bounded(10001);
                m_zombieSpawnTimer->start(nextInterval);
            });

    // 前 60 秒不生成僵尸
    m_zombieSpawnTimer->start(60000);

    // 游戏更新计时器
    m_gameUpdateTimer = new QTimer(this);

    connect(m_gameUpdateTimer,
            &QTimer::timeout,
            this,
            &PvZWindow::updateZombiesAndBullets);

    // 20 FPS，足够平滑，也更稳定
    m_gameUpdateTimer->start(50);

    // 豌豆射手每 2 秒攻击一次
    m_peaShootTimer = new QTimer(this);

    connect(m_peaShootTimer,
            &QTimer::timeout,
            this,
            &PvZWindow::firePeashooters);

    m_peaShootTimer->start(2000);
}

void PvZWindow::spawnZombie() {
    if (m_closing || !scene) {
        return;
    }

    QPixmap zombiePixmap(kZombieImagePath);

    if (zombiePixmap.isNull()) {
        qDebug() << "僵尸图片加载失败，请检查资源路径:" << kZombieImagePath;
        return;
    }

    int row = QRandomGenerator::global()->bounded(3);

    QPixmap scaledZombie = zombiePixmap.scaled(
        75,
        100,
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation
        );

    QGraphicsPixmapItem *zombieItem = scene->addPixmap(scaledZombie);

    qreal x = 830;
    qreal y = row * 120 + 60;

    zombieItem->setPos(
        x,
        y - zombieItem->boundingRect().height() / 2.0
        );

    zombieItem->setZValue(20);

    Zombie zombie;
    zombie.item = zombieItem;
    zombie.row = row;
    zombie.hp = 15;

    // 很慢的移动速度
    // 更新间隔是 50ms，即每秒 20 次
    // 0.10~0.16 像素/帧，约 2~3.2 像素/秒
    zombie.speed = 0.3 + QRandomGenerator::global()->bounded(7) / 100.0;

    m_zombies.append(zombie);

    qDebug() << "刷新僵尸，行:" << row << "速度:" << zombie.speed;
}

void PvZWindow::updateZombiesAndBullets() {
    if (m_closing || !scene) {
        return;
    }

    // 1. 移动僵尸
    for (int i = m_zombies.size() - 1; i >= 0; --i) {
        if (i < 0 || i >= m_zombies.size()) {
            continue;
        }

        Zombie &zombie = m_zombies[i];

        if (!zombie.item) {
            m_zombies.removeAt(i);
            continue;
        }

        QPointF pos = zombie.item->pos();
        pos.setX(pos.x() - zombie.speed);
        zombie.item->setPos(pos);

        // 走到最左边，暂时删除
        // 后续可以改为游戏失败
        if (pos.x() < -100) {
            removeZombie(i);
        }
    }

    // 2. 移动子弹
    for (int i = m_bullets.size() - 1; i >= 0; --i) {
        if (i < 0 || i >= m_bullets.size()) {
            continue;
        }

        Bullet &bullet = m_bullets[i];

        if (!bullet.item) {
            m_bullets.removeAt(i);
            continue;
        }

        QPointF pos = bullet.item->pos();
        pos.setX(pos.x() + bullet.speed);
        bullet.item->setPos(pos);

        if (pos.x() > 850) {
            removeBullet(i);
        }
    }

    // 3. 碰撞检测
    for (int b = m_bullets.size() - 1; b >= 0; --b) {
        if (b < 0 || b >= m_bullets.size()) {
            continue;
        }

        Bullet &bullet = m_bullets[b];

        if (!bullet.item) {
            continue;
        }

        QRectF bulletRect = bullet.item->sceneBoundingRect();

        bool bulletHit = false;

        for (int z = m_zombies.size() - 1; z >= 0; --z) {
            if (z < 0 || z >= m_zombies.size()) {
                continue;
            }

            Zombie &zombie = m_zombies[z];

            if (!zombie.item) {
                continue;
            }

            if (bullet.row != zombie.row) {
                continue;
            }

            QRectF zombieRect = zombie.item->sceneBoundingRect();

            if (bulletRect.intersects(zombieRect)) {
                removeBullet(b);
                damageZombie(z);
                bulletHit = true;
                break;
            }
        }

        if (bulletHit) {
            continue;
        }
    }
}

void PvZWindow::firePeashooters() {
    if (m_closing || !scene) {
        return;
    }

    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 9; ++col) {
            GridCell &cell = m_grid[row][col];

            if (!cell.occupied ||
                cell.type != PlantType::Peashooter ||
                !cell.plantItem) {
                continue;
            }

            qreal plantX = 100 + col * 80 + 40;

            if (hasZombieInRowAhead(row, plantX)) {
                createBullet(row, col);
            }
        }
    }
}

bool PvZWindow::hasZombieInRowAhead(int row, qreal plantX) const {
    for (const Zombie &zombie : m_zombies) {
        if (!zombie.item) {
            continue;
        }

        if (zombie.row != row) {
            continue;
        }

        qreal zombieX = zombie.item->pos().x();

        // 僵尸在豌豆射手右边才攻击
        if (zombieX > plantX) {
            return true;
        }
    }

    return false;
}

void PvZWindow::createBullet(int row, int col) {
    if (m_closing || !scene) {
        return;
    }

    QPixmap bulletPixmap(kPeaBulletImagePath);

    if (bulletPixmap.isNull()) {
        qDebug() << "豌豆子弹图片加载失败，请检查资源路径:" << kPeaBulletImagePath;
        return;
    }

    QPixmap scaledBullet = bulletPixmap.scaled(
        24,
        24,
        Qt::KeepAspectRatio,
        Qt::SmoothTransformation
        );

    QGraphicsPixmapItem *bulletItem = scene->addPixmap(scaledBullet);

    qreal x = 100 + col * 80 + 70;
    qreal y = row * 120 + 45;

    bulletItem->setPos(x, y);
    bulletItem->setZValue(50);

    Bullet bullet;
    bullet.item = bulletItem;
    bullet.row = row;
    bullet.speed = 8.0;

    m_bullets.append(bullet);

    qDebug() << "豌豆射手发射子弹，行:" << row << "列:" << col;
}

void PvZWindow::damageZombie(int zombieIndex) {
    if (m_closing) {
        return;
    }

    if (zombieIndex < 0 || zombieIndex >= m_zombies.size()) {
        return;
    }

    Zombie &zombie = m_zombies[zombieIndex];

    zombie.hp -= 1;

    qDebug() << "僵尸被击中，剩余血量:" << zombie.hp;

    if (zombie.hp <= 0) {
        removeZombie(zombieIndex);
    }
}

void PvZWindow::removeZombie(int zombieIndex) {
    if (zombieIndex < 0 || zombieIndex >= m_zombies.size()) {
        return;
    }

    Zombie zombie = m_zombies.takeAt(zombieIndex);

    if (zombie.item) {
        if (scene) {
            scene->removeItem(zombie.item);
        }

        delete zombie.item;
        zombie.item = nullptr;
    }
}

void PvZWindow::removeBullet(int bulletIndex) {
    if (bulletIndex < 0 || bulletIndex >= m_bullets.size()) {
        return;
    }

    Bullet bullet = m_bullets.takeAt(bulletIndex);

    if (bullet.item) {
        if (scene) {
            scene->removeItem(bullet.item);
        }

        delete bullet.item;
        bullet.item = nullptr;
    }
}

void PvZWindow::clearZombiesAndBullets() {
    for (int i = m_zombies.size() - 1; i >= 0; --i) {
        removeZombie(i);
    }

    for (int i = m_bullets.size() - 1; i >= 0; --i) {
        removeBullet(i);
    }
}

// ==================== 关闭清理 ====================

void PvZWindow::cleanupGameResources() {
    if (m_cleaned) {
        return;
    }

    m_cleaned = true;
    m_closing = true;

    // 停止并断开植物动画计时器
    if (m_animTimer) {
        m_animTimer->stop();
        m_animTimer->disconnect();
    }

    // 停止并断开僵尸刷新计时器
    if (m_zombieSpawnTimer) {
        m_zombieSpawnTimer->stop();
        m_zombieSpawnTimer->disconnect();
    }

    // 停止并断开游戏更新计时器
    if (m_gameUpdateTimer) {
        m_gameUpdateTimer->stop();
        m_gameUpdateTimer->disconnect();
    }

    // 停止并断开豌豆射手攻击计时器
    if (m_peaShootTimer) {
        m_peaShootTimer->stop();
        m_peaShootTimer->disconnect();
    }

    // 停止向日葵阳光计时器
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 9; ++c) {
            if (m_grid[r][c].sunTimer) {
                m_grid[r][c].sunTimer->stop();
                m_grid[r][c].sunTimer->disconnect();
            }
        }
    }

    // 清理僵尸和子弹
    clearZombiesAndBullets();

    // 清理场上的阳光
    for (int i = m_sunItems.size() - 1; i >= 0; --i) {
        SunItem *sunItem = m_sunItems[i];

        if (sunItem) {
            if (scene) {
                scene->removeItem(sunItem);
            }

            delete sunItem;
        }
    }

    m_sunItems.clear();

    // 预览对象由 scene 管理，这里只置空，防止后续误访问
    m_previewItem = nullptr;

    qDebug() << "PvZWindow 游戏资源已安全清理";
}

// ==================== 窗口拖动 ====================

void PvZWindow::mousePressEvent(QMouseEvent *event) {
    if (m_closing) {
        return;
    }

    if (event->button() == Qt::LeftButton && event->pos().y() <= 30) {
        m_dragging = true;
        m_dragStart = event->globalPosition().toPoint();
        m_windowStart = pos();
    }
}

void PvZWindow::mouseMoveEvent(QMouseEvent *event) {
    if (m_closing) {
        return;
    }

    if (m_dragging) {
        QPoint delta = event->globalPosition().toPoint() - m_dragStart;
        QPoint newPos = m_windowStart + delta;

        if (QWidget *pw = parentWidget()) {
            newPos.setX(qBound(0, newPos.x(), pw->width()  - width()));
            newPos.setY(qBound(0, newPos.y(), pw->height() - height()));
        }

        move(newPos);
    }
}

void PvZWindow::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_dragging = false;
    }
}

void PvZWindow::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);

    if (!view || m_closing) {
        return;
    }

    int newHeight = height() - 30 - 36 - 60;

    if (newHeight > 100) {
        view->setFixedHeight(newHeight);
    }
}