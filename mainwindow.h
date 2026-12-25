#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsScene>
#include <QGraphicsEllipseItem>
#include <QGraphicsPolygonItem>
#include <QGraphicsPathItem>
#include <QGraphicsView>
#include <QPushButton>
#include <QLabel>
#include "convex_ops.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void computeDifference();
    void nextPolygon();
    void clearAll();

private:
    Ui::MainWindow *ui;

    QGraphicsView *view = nullptr;
    QGraphicsScene *scene = nullptr;
    QLabel *labelInfo = nullptr;

    std::vector<geometry::Point> ptsA, ptsB;
    std::vector<QGraphicsEllipseItem*> itemsA, itemsB;
    QGraphicsPolygonItem *polyA = nullptr;
    QGraphicsPolygonItem *polyB = nullptr;
    std::vector<QGraphicsPathItem*> resultItems;

    int stage = 0;
    QPointF toMath(const QPointF &p) const;
    QPointF toScreen(const QPointF &p) const;
    void drawPolygon(const std::vector<geometry::Point> &poly,
                     QGraphicsPolygonItem *&target,
                     const QColor &pen, const QColor &brush);
    void clearResult();
};

#endif