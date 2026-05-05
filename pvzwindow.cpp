#include "pvzwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGraphicsPixmapItem>
#include <QPen>
#include <QBrush>
#include <QFont>
#include <QApplication>
#include <QCloseEvent>
#include <QMovie>
#include <QDebug>

PvZWindow::PvZWindow(QWidget *parent)
    : QWidget(parent)
{
    // ★ 关键：只用 FramelessWindowHint，不用 Qt::Window 或 Qt::SubWindow
    setWindowFlags(Qt::FramelessWindowHint);
    setAutoFillBackground(true);

    QPalette p;
    p.setColor(QPalette::Window, QColor("#2d2d2d"));
    setPalette(p);

    initUI();
    initGameScene();
    initGameLoop();
}

PvZWindow::~PvZWindow() {}

void PvZWindow::closeEvent(QCloseEvent *event) {
    // 停止动画计时器，防止崩溃
    if (m_animTimer) {
        m_animTimer->stop();
    }
    // 销毁自己（触发 destroyed 信号，通知 MainWindow 清空指针）
    deleteLater();
    event->accept();
}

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

    titleLabel = new QLabel("🎮 植物大战僵尸 - 摸鱼版", titleBar);
    titleLabel->setStyleSheet("color: white; font-size: 13px; font-weight: bold;");
    titleLayout->addWidget(titleLabel);
    titleLayout->addStretch();

    btnClose = new QPushButton("✕", titleBar);
    btnClose->setFixedSize(24, 24);
    btnClose->setStyleSheet(
        "QPushButton { background: #c0392b; color: white; border-radius: 12px; "
        "font-weight: bold; } QPushButton:hover { background: #e74c3c; }"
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

    sunLabel = new QLabel("☀️ 阳光: 150", topBar);
    sunLabel->setStyleSheet("color: #FFD700; font-size: 15px; font-weight: bold;");
    topLayout->addWidget(sunLabel);
    topLayout->addStretch();

    QLabel *waveLabel = new QLabel("🌊 无尽模式", topBar);
    waveLabel->setStyleSheet("color: white; font-size: 13px;");
    topLayout->addWidget(waveLabel);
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

    QLabel *infoLabel = new QLabel("点击植物 → 移到草地 → 点击放置", toolBar);
    infoLabel->setStyleSheet("color: #95a5a6; font-size: 12px;");
    toolLayout->addWidget(infoLabel);
    mainLayout->addWidget(toolBar);

    // ---- 按钮点击 ----
    connect(btnSunflower, &QPushButton::clicked, this, [this]() {
        if (m_plantingType == PlantType::Sunflower) cancelPlanting();
        else startPlanting(PlantType::Sunflower);
    });
    connect(btnPeashooter, &QPushButton::clicked, this, [this]() {
        if (m_plantingType == PlantType::Peashooter) cancelPlanting();
        else startPlanting(PlantType::Peashooter);
    });

    // ---- GameView 信号 ----
    connect(view, &GameView::mousePressedOnScene, this, [this](QPointF pos, Qt::MouseButton btn) {
        if (btn == Qt::RightButton) { cancelPlanting(); return; }
        if (m_plantingType != PlantType::None && btn == Qt::LeftButton) {
            QPointF grid = screenToGrid(pos);
            int row = (int)grid.x();
            int col = (int)grid.y();
            if (isValidGrid(row, col)) {
                int cost = (m_plantingType == PlantType::Sunflower) ? 50 : 100;
                if (m_sunCount >= cost) placePlant(row, col, m_plantingType);
            }
        }
    });
    connect(view, &GameView::mouseMovedOnScene, this, [this](QPointF pos) {
        updatePreview(pos);
    });
}

void PvZWindow::initGameScene() {
    scene = new QGraphicsScene(this);
    scene->setSceneRect(0, 0, 820, 360);
    scene->setBackgroundBrush(QBrush(QColor("#3d7a33")));

    QColor grassColors[3] = {QColor("#4a8c3f"), QColor("#5a9c4f"), QColor("#4a8c3f")};
    for (int row = 0; row < 3; ++row) {
        scene->addRect(0, row * 120, 820, 120, QPen(Qt::NoPen), QBrush(grassColors[row]));
    }

    QPen gridPen(QColor(255, 255, 255, 50));
    for (int col = 0; col <= 9; ++col)
        scene->addLine(col * 80 + 100, 0, col * 80 + 100, 360, gridPen);
    for (int row = 0; row <= 3; ++row)
        scene->addLine(100, row * 120, 820, row * 120, gridPen);

    scene->addRect(0, 0, 100, 360, QPen(Qt::NoPen), QBrush(QColor("#8B4513")));
    scene->addRect(0, 0, 100, 12,  QPen(Qt::NoPen), QBrush(QColor("#A0522D")));

    view->setScene(scene);
}

// ★ 简化版动画：如果 GIF 加载失败也不崩溃 ★
void PvZWindow::initGameLoop() {
    // 加载向日葵 GIF
    QVector<QPixmap> sunFrames;
    int sunFrameCount = 0;
    QMovie *sunMovie = new QMovie(":/Sunflower.gif");
    if (sunMovie->isValid()) {
        sunMovie->setCacheMode(QMovie::CacheAll);
        sunFrameCount = sunMovie->frameCount();
        qDebug() << "向日葵帧数:" << sunFrameCount;
        for (int i = 0; i < sunFrameCount; ++i) {
            sunMovie->jumpToFrame(i);
            sunFrames.append(sunMovie->currentPixmap());
        }
    } else {
        qDebug() << "Sunflower.gif 未找到，向日葵无动画";
    }
    delete sunMovie;

    // 加载豌豆射手 GIF
    QVector<QPixmap> peaFrames;
    int peaFrameCount = 0;
    QMovie *peaMovie = new QMovie(":/Peashooter.gif");
    if (peaMovie->isValid()) {
        peaMovie->setCacheMode(QMovie::CacheAll);
        peaFrameCount = peaMovie->frameCount();
        qDebug() << "豌豆射手帧数:" << peaFrameCount;
        for (int i = 0; i < peaFrameCount; ++i) {
            peaMovie->jumpToFrame(i);
            peaFrames.append(peaMovie->currentPixmap());
        }
    } else {
        qDebug() << "Peashooter.gif 未找到，豌豆射手无动画";
    }
    delete peaMovie;

    // GIF 都没找到就直接返回
    if (sunFrameCount == 0 && peaFrameCount == 0) {
        qDebug() << "无动画文件，跳过动画计时器";
        return;
    }

    // 动画计时器
    m_animTimer = new QTimer(this);
    connect(m_animTimer, &QTimer::timeout, this,
            [this, sunFrames, sunFrameCount, peaFrames, peaFrameCount]() {
                m_animFrame++;
                for (int r = 0; r < 3; ++r) {
                    for (int c = 0; c < 9; ++c) {
                        if (!m_grid[r][c].occupied) continue;

                        if (m_grid[r][c].type == PlantType::Sunflower && sunFrameCount > 0) {
                            int frame = m_animFrame % sunFrameCount;
                            m_grid[r][c].plantItem->setPixmap(
                                sunFrames[frame].scaled(70, 100, Qt::KeepAspectRatio, Qt::SmoothTransformation));
                        }
                        if (m_grid[r][c].type == PlantType::Peashooter && peaFrameCount > 0) {
                            int frame = m_animFrame % peaFrameCount;
                            m_grid[r][c].plantItem->setPixmap(
                                peaFrames[frame].scaled(70, 100, Qt::KeepAspectRatio, Qt::SmoothTransformation));
                        }
                    }
                }
            });
    m_animTimer->start(200);
}

// ==================== 种植交互 ====================

void PvZWindow::startPlanting(PlantType type) {
    m_plantingType = type;

    QString highlight = "QPushButton { background: #f39c12; color: white; font-size: 11px; "
                        "border-radius: 5px; border: 3px solid #e67e22; }"
                        "QPushButton:hover { background: #f1c40f; }";
    QString normalSun = "QPushButton { background: #5a8a3c; color: white; font-size: 11px; "
                        "border-radius: 5px; border: 2px solid #3a6a2c; }"
                        "QPushButton:hover { background: #7aaa5c; }";
    QString normalPea = "QPushButton { background: #3c7a5a; color: white; font-size: 11px; "
                        "border-radius: 5px; border: 2px solid #2c5a4a; }"
                        "QPushButton:hover { background: #5c9a7a; }";

    btnSunflower->setStyleSheet(type == PlantType::Sunflower ? highlight : normalSun);
    btnPeashooter->setStyleSheet(type == PlantType::Peashooter ? highlight : normalPea);

    if (!m_previewItem) {
        m_previewItem = scene->addPixmap(QPixmap());
        m_previewItem->setOpacity(0.6);
        m_previewItem->setZValue(100);
    }

    QPixmap previewPix(type == PlantType::Sunflower ? ":/Sunflower.gif" : ":/Peashooter.gif");
    m_previewItem->setPixmap(previewPix.scaled(70, 100, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    m_previewItem->setVisible(false);
    view->setCursor(Qt::CrossCursor);
}

void PvZWindow::cancelPlanting() {
    m_plantingType = PlantType::None;
    m_previewRow = -1;
    m_previewCol = -1;
    if (m_previewItem) m_previewItem->setVisible(false);

    btnSunflower->setStyleSheet(
        "QPushButton { background: #5a8a3c; color: white; font-size: 11px; "
        "border-radius: 5px; border: 2px solid #3a6a2c; }"
        "QPushButton:hover { background: #7aaa5c; }");
    btnPeashooter->setStyleSheet(
        "QPushButton { background: #3c7a5a; color: white; font-size: 11px; "
        "border-radius: 5px; border: 2px solid #2c5a4a; }"
        "QPushButton:hover { background: #5c9a7a; }");
    view->setCursor(Qt::ArrowCursor);
}

QPointF PvZWindow::screenToGrid(const QPointF &scenePos) {
    int col = (int)(scenePos.x() - 100) / 80;
    int row = (int)(scenePos.y()) / 120;
    return QPointF(row, col);
}

bool PvZWindow::isValidGrid(int row, int col) {
    return row >= 0 && row < 3 && col >= 0 && col < 9 && !m_grid[row][col].occupied;
}

void PvZWindow::placePlant(int row, int col, PlantType type) {
    int cost = (type == PlantType::Sunflower) ? 50 : 100;
    m_sunCount -= cost;
    sunLabel->setText(QString("☀️ 阳光: %1").arg(m_sunCount));

    qreal x = 100 + col * 80 + 40;
    qreal y = row * 120 + 60;

    QPixmap plantPix(type == PlantType::Sunflower ? ":/Sunflower.gif" : ":/Peashooter.gif");
    QGraphicsPixmapItem *plantItem = scene->addPixmap(QPixmap());
    plantItem->setPixmap(plantPix.scaled(70, 100, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    plantItem->setPos(x - plantItem->boundingRect().width() / 2.0,
                      y - plantItem->boundingRect().height() / 2.0);
    plantItem->setZValue(5);

    m_grid[row][col].occupied = true;
    m_grid[row][col].plantItem = plantItem;
    m_grid[row][col].type = type;

    cancelPlanting();
}

void PvZWindow::updatePreview(const QPointF &scenePos) {
    if (m_plantingType == PlantType::None || !m_previewItem) return;

    QPointF grid = screenToGrid(scenePos);
    int row = (int)grid.x();
    int col = (int)grid.y();

    if (row == m_previewRow && col == m_previewCol) return;
    m_previewRow = row;
    m_previewCol = col;

    if (isValidGrid(row, col)) {
        qreal x = 100 + col * 80 + 40;
        qreal y = row * 120 + 60;
        m_previewItem->setPos(x - m_previewItem->boundingRect().width() / 2.0,
                              y - m_previewItem->boundingRect().height() / 2.0);
        m_previewItem->setVisible(true);
    } else {
        m_previewItem->setVisible(false);
    }
}

// ==================== 窗口拖动 ====================
void PvZWindow::mousePressEvent(QMouseEvent *event) {
    if (event->pos().y() <= 30) {
        m_dragging = true;
        m_dragStart = event->globalPosition().toPoint();
        m_windowStart = pos();
    }
}

void PvZWindow::mouseMoveEvent(QMouseEvent *event) {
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
    if (event->button() == Qt::LeftButton) m_dragging = false;
}

void PvZWindow::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    int newHeight = height() - 30 - 36 - 60;
    if (newHeight > 100) view->setFixedHeight(newHeight);
}