#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QBrush>
#include <QPainterPath>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    auto *central = new QWidget(this);
    auto *mainLayout = new QVBoxLayout(central);

    view = new QGraphicsView(this);
    mainLayout->addWidget(view, 1);

    auto *controls = new QHBoxLayout();
    auto *btnDiff = new QPushButton("A \\ B", this);
    auto *btnNext = new QPushButton("Следующий многоугольник", this);
    auto *btnClear = new QPushButton("Очистить", this);
    labelInfo = new QLabel("Кликами рисуем A, затем B", this);

    controls->addWidget(btnDiff);
    controls->addWidget(btnNext);
    controls->addWidget(btnClear);
    controls->addStretch();
    controls->addWidget(labelInfo);
    mainLayout->addLayout(controls);

    setCentralWidget(central);

    scene = new QGraphicsScene(this);
    scene->setSceneRect(0, 0, 800, 600);
    view->setScene(scene);
    view->setRenderHint(QPainter::Antialiasing);
    view->viewport()->installEventFilter(this);

    connect(btnDiff, &QPushButton::clicked, this, &MainWindow::computeDifference);
    connect(btnNext, &QPushButton::clicked, this, &MainWindow::nextPolygon);
    connect(btnClear, &QPushButton::clicked, this, &MainWindow::clearAll);

    setFixedSize(1000, 680);
}

MainWindow::~MainWindow()
{
    delete ui;
}

QPointF MainWindow::toMath(const QPointF &p) const { return QPointF(p.x(), -p.y()); }
QPointF MainWindow::toScreen(const QPointF &p) const { return QPointF(p.x(), -p.y()); }

bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == view->viewport() && event->type() == QEvent::MouseButtonPress) {
        auto *me = static_cast<QMouseEvent*>(event);
        if (me->button() == Qt::LeftButton && stage < 2) {
            QPointF sp = view->mapToScene(me->pos());
            QPointF mp = toMath(sp);
            auto *dot = scene->addEllipse(sp.x() - 4, sp.y() - 4, 8, 8,
                                          QPen(Qt::black),
                                          QBrush(stage == 0 ? Qt::blue : QColor(230, 140, 20)));
            if (stage == 0) { ptsA.push_back({mp.x(), mp.y()}); itemsA.push_back(dot); }
            else { ptsB.push_back({mp.x(), mp.y()}); itemsB.push_back(dot); }
        }
    }
    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::nextPolygon()
{
    if (stage == 0 && ptsA.size() >= 3) {
        auto hullA = geometry::convexHull(ptsA);
        drawPolygon(hullA, polyA, QColor(30, 100, 220), QColor(30, 100, 220, 60));
        stage = 1;
        labelInfo->setText("Теперь кликами рисуем B");
    } else if (stage == 1 && ptsB.size() >= 3) {
        auto hullB = geometry::convexHull(ptsB);
        drawPolygon(hullB, polyB, QColor(230, 90, 20), QColor(230, 90, 20, 60));
        stage = 2;
        labelInfo->setText("Готово: нажмите A \\ B");
    }
}

void MainWindow::drawPolygon(const std::vector<geometry::Point> &poly,
                             QGraphicsPolygonItem *&target,
                             const QColor &pen, const QColor &brush)
{
    if (target) { scene->removeItem(target); delete target; target = nullptr; }
    if (poly.size() < 3) return;
    QPolygonF qp;
    for (const auto &p : poly) qp << toScreen(QPointF(p.x, p.y));
    target = scene->addPolygon(qp, QPen(pen, 2), QBrush(brush));
    target->setZValue(-1);
}

void MainWindow::clearResult()
{
    for (auto *item : resultItems) {
        scene->removeItem(item);
        delete item;
    }
    resultItems.clear();
}

void MainWindow::computeDifference()
{
    clearResult();
    auto hullA = geometry::convexHull(ptsA);
    auto hullB = geometry::convexHull(ptsB);
    auto loops = geometry::convexDifference(hullA, hullB);

    if (loops.empty()) {
        labelInfo->setText("A \\ B: пусто");
        return;
    }

    for (const auto &loop : loops) {
        QPainterPath path;
        QPolygonF qp;
        for (const auto &p : loop) qp << toScreen(QPointF(p.x, p.y));
        path.addPolygon(qp);
        path.closeSubpath();

        auto *item = scene->addPath(path, QPen(QColor(200, 40, 40), 2),
                                    QBrush(QColor(200, 40, 40, 110)));
        item->setZValue(1);
        resultItems.push_back(item);
    }

    labelInfo->setText(QString("A \\ B: контуров %1").arg(loops.size()));
}

void MainWindow::clearAll()
{
    scene->clear();
    ptsA.clear(); ptsB.clear();
    itemsA.clear(); itemsB.clear();
    polyA = polyB = nullptr;
    resultItems.clear();
    stage = 0;
    labelInfo->setText("Кликами рисуем A, затем B");
}