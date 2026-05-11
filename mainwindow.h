#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QMouseEvent>
#include <QVBoxLayout>
#include <QPoint>
#include <QTimer>
class QQWindow;

// ==================== DraggableItem ====================
class DraggableItem : public QWidget {
    Q_OBJECT

public:
    explicit DraggableItem(const QString &text, const QString &iconPath,
                           int iconSize = 64, QWidget *parent = nullptr)
        : QWidget(parent), m_iconSize(iconSize)
    {
        iconLabel = new QLabel(this);
        QPixmap pix(iconPath);
        iconLabel->setPixmap(pix.scaled(m_iconSize, m_iconSize,
                                        Qt::KeepAspectRatio, Qt::SmoothTransformation));
        iconLabel->setAlignment(Qt::AlignCenter);

        textLabel = new QLabel(text, this);
        textLabel->setAlignment(Qt::AlignCenter);
        textLabel->setStyleSheet(
            "color: #000000;"
            "font-size: 11px;"
            "font-weight: bold;"
            "background: rgba(255,255,255,180);"
            "border-radius: 3px;"
            "padding: 1px 4px;"
            );

        QVBoxLayout *layout = new QVBoxLayout(this);
        layout->addWidget(iconLabel);
        layout->addWidget(textLabel);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(2);

        setLayout(layout);
        adjustSize();
        setAttribute(Qt::WA_TranslucentBackground);
    }

signals:
    void doubleClicked(const QString &name);

protected:
    QLabel *iconLabel;
    QLabel *textLabel;
    int m_iconSize;
    QPoint m_dragStart;
    QPoint m_widgetStart;

    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton) {
            m_dragStart = event->globalPosition().toPoint();
            m_widgetStart = pos();
        }
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        if (event->buttons() & Qt::LeftButton) {
            QPoint delta = event->globalPosition().toPoint() - m_dragStart;
            QPoint newPos = m_widgetStart + delta;
            if (QWidget *pw = parentWidget()) {
                newPos.setX(qBound(0, newPos.x(), pw->width()  - width()));
                newPos.setY(qBound(0, newPos.y(), pw->height() - height()));
            }
            move(newPos);
        }
    }

    void mouseDoubleClickEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton) {
            emit doubleClicked(textLabel->text());
        }
    }
};

// ==================== MainWindow ====================
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onIconDoubleClicked(const QString &name);
    void onPvZWindowClosed();
    void onQQWindowClosed();
    void onSlackTimeout();

private:
    void openPvZ();
    void openQQ();
    void openThisPC();
    void openFolder();

    QWidget *m_pvzWindow = nullptr;
    QWidget *m_qqWindow = nullptr;
    QTimer *m_slackTimer = nullptr;
};

#endif // MAINWINDOW_H