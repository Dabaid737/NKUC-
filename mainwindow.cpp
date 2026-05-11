#include <QMessageBox>
#include <QPixmap>
#include <QPalette>
#include <QApplication>
#include <QRandomGenerator>
#include "pvzwindow.h"
#include "qqwindow.h"
#include "gameview.h"
#include "mainwindow.h"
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


void MainWindow::onQQWindowClosed() {
    m_qqWindow = nullptr;
}

void MainWindow::openThisPC() {
    QMessageBox::information(this, "此电脑", "此电脑窗口");
}

void MainWindow::openFolder() {
    QMessageBox::information(this, "新建文件夹", "文件夹窗口");
}




//





void MainWindow::openPvZ() {
    if (m_pvzWindow) {
        m_pvzWindow->show();
        m_pvzWindow->raise();
        return;
    }

    m_pvzWindow = new PvZWindow(this);
    m_pvzWindow->setGeometry(100, 50, 960, 520);
    connect(m_pvzWindow, &QObject::destroyed, this, &MainWindow::onPvZWindowClosed);

//启动 2 分钟 (120000 毫秒) 计时器
    if (!m_slackTimer) {
        m_slackTimer = new QTimer(this);
        m_slackTimer->setSingleShot(true); // 只触发一次标准的两分钟计时器
        connect(m_slackTimer, &QTimer::timeout, this, &MainWindow::onSlackTimeout);
    }
    m_slackTimer->start(120000); // 2分钟后老板来查岗
    m_pvzWindow->show();
    m_pvzWindow->raise();
}
//摸鱼超时后，老板出击
void MainWindow::onSlackTimeout() {
    // 如果这时候QQ聊天窗没开，强制自动弹开
    if (!m_qqWindow) {
        openQQ();
    } else {
        // 如果已经开了，就把它强制顶到最前面
        m_qqWindow->show();
        m_qqWindow->raise();
    }
    // 调用 QQ 窗口里的老板发火接口
    QQWindow *qq = qobject_cast<QQWindow*>(m_qqWindow);
    if (qq) {
        qq->triggerBossUrge();
    }
}
/*
void QQWindow::triggerBossUrge() {
setWaitingState(true);
appendSystemMessage("（系统检测到你已经在长时间摸鱼，已经通知老板……）");

// 构建一个隐形的系统提示词，发送给 LLM（这段字不会显示在用户的聊天中）
QString secretPrompt = "你的员工目前正在玩《植物大战僵尸》疯狂摸鱼，已经超过2分钟没有理你，请你立刻用阴阳怪气、充满爹味的职场老板口气骂他，问他是不是不想干了！";

callLLMHttp(secretPrompt);//调用大模型，并把隐形的提示词发给大模型
}
*/

void MainWindow::openQQ() {
    if (m_qqWindow) {
        m_qqWindow->show();
        m_qqWindow->raise();
        return;
    }

    //创建窗口
    QQWindow *qq = new QQWindow(this);
    m_qqWindow = qq;
    m_qqWindow->setGeometry(600, 80, 520, 620);

    connect(m_qqWindow, &QObject::destroyed, this, &MainWindow::onQQWindowClosed);

    //实现随机重启计时器的功能
    connect(qq, &QQWindow::bossReplyFinished, this, [this]() {
        // 如果游戏还没关，且计时器存在
        if (m_pvzWindow && m_slackTimer) {
            // 生成一个 1 到 3 分钟之间的随机毫秒数
            // 60,000ms (1分钟) + [0, 120,000)ms (0-2分钟)
            int randomTime = 60000 + QRandomGenerator::global()->bounded(120000);

            m_slackTimer->start(randomTime);
        }
    });

    m_qqWindow->show();
    m_qqWindow->raise();
}
//员工关闭游戏则停止计时
void MainWindow::onPvZWindowClosed() {
    m_pvzWindow = nullptr;

    //计时器停止，老板忍了
    if (m_slackTimer && m_slackTimer->isActive()) {
        m_slackTimer->stop();
    }
}

