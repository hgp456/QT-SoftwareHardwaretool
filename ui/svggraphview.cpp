#include "svggraphview.h"

#include <QGraphicsSvgItem>
#include <QPainter>
#include <QResizeEvent>
#include <QSvgRenderer>
#include <QShowEvent>
#include <QTimer>
#include <QWheelEvent>

SvgGraphView::SvgGraphView(QWidget *parent)
    : QGraphicsView(parent)
    , scene_(new QGraphicsScene(this))
{
    setScene(scene_);
    setRenderHint(QPainter::Antialiasing, true);
    setRenderHint(QPainter::SmoothPixmapTransform, true);
    setDragMode(QGraphicsView::ScrollHandDrag);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setBackgroundBrush(Qt::white);
    setFrameShape(QFrame::NoFrame);
    setAlignment(Qt::AlignCenter);
    setMinimumSize(120, 120);
}

SvgGraphView::~SvgGraphView()
{
    delete renderer_;
}

bool SvgGraphView::loadSvg(const QByteArray &svg, QString *error)
{
    auto *renderer = new QSvgRenderer(svg);
    if (!renderer->isValid()) {
        delete renderer;
        if (error)
            *error = QStringLiteral("SVG 内容无效");
        return false;
    }

    clearSvg();
    renderer_ = renderer;
    svgData_ = svg;

    item_ = new QGraphicsSvgItem();
    item_->setSharedRenderer(renderer_);
    scene_->addItem(item_);
    scene_->setSceneRect(item_->boundingRect());

    zoom_ = 1.0;
    autoFit_ = true;
    fitIfNeeded();
    QTimer::singleShot(0, this, [this] { fitIfNeeded(); });
    return true;
}

void SvgGraphView::clearSvg()
{
    scene_->clear();
    item_ = nullptr;
    delete renderer_;
    renderer_ = nullptr;
    svgData_.clear();
}

void SvgGraphView::zoomIn()
{
    applyZoom(1.25);
}

void SvgGraphView::zoomOut()
{
    applyZoom(0.8);
}

void SvgGraphView::fitToView()
{
    autoFit_ = true;
    fitIfNeeded();
}

void SvgGraphView::applyZoom(double factor)
{
    if (!renderer_)
        return;
    autoFit_ = false;
    const double next = zoom_ * factor;
    if (next < 0.1 || next > 20.0)
        return;
    zoom_ = next;
    scale(factor, factor);
}

void SvgGraphView::fitIfNeeded()
{
    if (!autoFit_ || !item_)
        return;
    fitInView(item_->boundingRect(), Qt::KeepAspectRatio);
    zoom_ = 1.0;
}

void SvgGraphView::wheelEvent(QWheelEvent *event)
{
    if (!renderer_) {
        QGraphicsView::wheelEvent(event);
        return;
    }

    const double factor = event->angleDelta().y() > 0 ? 1.15 : 1.0 / 1.15;
    applyZoom(factor);
    event->accept();
}

void SvgGraphView::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    fitIfNeeded();
}

void SvgGraphView::showEvent(QShowEvent *event)
{
    QGraphicsView::showEvent(event);
    if (autoFit_)
        QTimer::singleShot(0, this, [this] { fitIfNeeded(); });
}
