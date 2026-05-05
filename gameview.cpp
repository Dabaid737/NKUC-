#include "gameview.h"

GameView::GameView(QWidget *parent) : QGraphicsView(parent) {
    setMouseTracking(true);
}

void GameView::mousePressEvent(QMouseEvent *event) {
    QPointF scenePos = mapToScene(event->pos());
    emit mousePressedOnScene(scenePos, event->button());
    QGraphicsView::mousePressEvent(event);
}

void GameView::mouseMoveEvent(QMouseEvent *event) {
    QPointF scenePos = mapToScene(event->pos());
    emit mouseMovedOnScene(scenePos);
    QGraphicsView::mouseMoveEvent(event);
}