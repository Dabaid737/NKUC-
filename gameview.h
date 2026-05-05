#ifndef GAMEVIEW_H
#define GAMEVIEW_H

#include <QGraphicsView>
#include <QMouseEvent>

class GameView : public QGraphicsView {
    Q_OBJECT
public:
    explicit GameView(QWidget *parent = nullptr);

signals:
    void mousePressedOnScene(QPointF scenePos, Qt::MouseButton button);
    void mouseMovedOnScene(QPointF scenePos);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
};

#endif // GAMEVIEW_H