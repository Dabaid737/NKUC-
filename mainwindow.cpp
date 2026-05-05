#include "mainwindow.h"
#include <QMessageBox>
#include <QPixmap>
#include <QPalette>
#include <QApplication>
#include "pvzwindow.h"
#include"qqwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setFixedSize(1200, 800);
    setWindowTitle("我的摸鱼桌面");

    // 桌面容器
    QWidget *desktopWidget = new QWidget(this);
    desktopWidget->setGeometry(0, 0, 1200, 800);
    setCentralWidget(desktopWidget);

    // 桌面背景
    QPixmap bkgnd(":/background.png");
    bkgnd = bkgnd.scaled(1200, 800, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QPalette deskPal;
    deskPal.setBrush(QPalette::Window, QBrush(bkgnd));
    desktopWidget->setPalette(deskPal);
    desktopWidget->setAutoFillBackground(true);

    // 创建四个桌面图标
    DraggableItem *pcItem  = new DraggableItem("此电脑",        ":/This PC.png",          64, desktopWidget);
    DraggableItem *folItem = new DraggableItem("新建文件夹",     ":/Clips.png",            64, desktopWidget);
    DraggableItem *pvzItem = new DraggableItem("植物大战僵尸",   ":/PlantsVSZombies.png",  64, desktopWidget);
    DraggableItem *qqItem  = new DraggableItem("QQ",           ":/QQ.png",               64, desktopWidget);

    pcItem->move(25, 25);     pcItem->show();
    folItem->move(25, 140);   folItem->show();
    pvzItem->move(25, 255);   pvzItem->show();
    qqItem->move(25, 370);    qqItem->show();

    pcItem->lower();
    folItem->lower();
    pvzItem->lower();
    qqItem->lower();

    // 连接双击信号
    connect(pcItem,  &DraggableItem::doubleClicked, this, &MainWindow::onIconDoubleClicked);
    connect(folItem, &DraggableItem::doubleClicked, this, &MainWindow::onIconDoubleClicked);
    connect(pvzItem, &DraggableItem::doubleClicked, this, &MainWindow::onIconDoubleClicked);
    connect(qqItem,  &DraggableItem::doubleClicked, this, &MainWindow::onIconDoubleClicked);
}

MainWindow::~MainWindow() {}

void MainWindow::onIconDoubleClicked(const QString &name) {
    if (name == "此电脑")        openThisPC();
    else if (name == "新建文件夹") openFolder();
    else if (name == "植物大战僵尸") openPvZ();
    else if (name == "QQ")       openQQ();
}

void MainWindow::openPvZ() {
    if (m_pvzWindow) {
        m_pvzWindow->show();
        m_pvzWindow->raise();
        return;
    }

    // ★ 父对象设为 MainWindow 自身，不是 centralWidget()
    m_pvzWindow = new PvZWindow(this);
    m_pvzWindow->setGeometry(100, 50, 960, 520);

    // ★ 窗口销毁时自动清空指针
    connect(m_pvzWindow, &QObject::destroyed, this, &MainWindow::onPvZWindowClosed);

    m_pvzWindow->show();
    m_pvzWindow->raise();
}

void MainWindow::onPvZWindowClosed() {
    m_pvzWindow = nullptr;
}

void MainWindow::openQQ() {
    if (m_qqWindow) {
        m_qqWindow->show();
        m_qqWindow->raise();
        return;
    }

    m_qqWindow = new QQWindow(this);
    m_qqWindow->setGeometry(600, 80, 520, 620);
    connect(m_qqWindow, &QObject::destroyed, this, &MainWindow::onQQWindowClosed);
    m_qqWindow->show();
    m_qqWindow->raise();
}

void MainWindow::onQQWindowClosed() {
    m_qqWindow = nullptr;
}

void MainWindow::openThisPC() {
    QMessageBox::information(this, "此电脑", "此电脑窗口（待实现）");
}

void MainWindow::openFolder() {
    QMessageBox::information(this, "新建文件夹", "文件夹窗口（待实现）");
}