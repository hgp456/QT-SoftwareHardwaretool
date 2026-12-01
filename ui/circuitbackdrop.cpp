#include "circuitbackdrop.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QVector>

CircuitBackdrop::CircuitBackdrop(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_OpaquePaintEvent, false);
}

void CircuitBackdrop::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QPainterPath clip;
    clip.addRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 18, 18);
    painter.setClipPath(clip);
    painter.fillRect(rect(), QColor(QStringLiteral("#0E211C")));

    // Pin grid / board texture.
    painter.setPen(QPen(QColor(255, 255, 255, 13), 1.0));
    for (int x = 14; x < width(); x += 20) {
        for (int y = 14; y < height(); y += 20)
            painter.drawPoint(x, y);
    }

    const qreal w = width();
    const qreal h = height();
    const QColor copper(184, 92, 56, 130);
    const QColor copperSoft(184, 92, 56, 55);
    const QColor mint(42, 157, 143, 115);

    auto trace = [&](const QVector<QPointF> &points, const QColor &color, qreal widthPx = 1.2) {
        if (points.size() < 2)
            return;
        QPainterPath path(points.first());
        for (int i = 1; i < points.size(); ++i)
            path.lineTo(points.at(i));
        painter.setPen(QPen(color, widthPx, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(path);
        painter.setBrush(color);
        painter.setPen(Qt::NoPen);
        for (const QPointF &point : points) {
            painter.drawEllipse(point, 2.0, 2.0);
            painter.drawEllipse(point, 4.5, 4.5);
        }
    };

    trace({QPointF(-10, h * 0.74), QPointF(w * 0.16, h * 0.74), QPointF(w * 0.22, h * 0.55),
           QPointF(w * 0.58, h * 0.55), QPointF(w * 0.66, h * 0.38)},
          copper);
    trace({QPointF(-10, h * 0.86), QPointF(w * 0.28, h * 0.86), QPointF(w * 0.38, h * 0.66),
           QPointF(w * 0.72, h * 0.66)},
          copperSoft);
    trace({QPointF(w * 0.02, h * 0.2), QPointF(w * 0.24, h * 0.2), QPointF(w * 0.3, h * 0.34),
           QPointF(w * 0.62, h * 0.34)},
          mint);

    // A small silicon die at the right edge.
    const QRectF chip(w * 0.75, h * 0.3, 118, 84);
    painter.setPen(QPen(QColor(184, 92, 56, 170), 1.2));
    painter.setBrush(QColor(255, 255, 255, 8));
    painter.drawRoundedRect(chip, 4, 4);
    painter.setPen(QPen(QColor(184, 92, 56, 90), 1.0));
    for (int i = 0; i < 5; ++i) {
        const qreal y = chip.top() + 12 + i * 14;
        painter.drawLine(QPointF(chip.left() - 7, y), QPointF(chip.left(), y));
        painter.drawLine(QPointF(chip.right(), y), QPointF(chip.right() + 7, y));
    }
    painter.setPen(QPen(QColor(42, 157, 143, 120), 1.0));
    painter.drawLine(QPointF(chip.center().x(), chip.top() + 8),
                     QPointF(chip.center().x(), chip.bottom() - 8));

    // A thin signal line along the bottom edge.
    painter.setPen(QPen(QColor(184, 92, 56, 55), 1.0));
    painter.drawLine(QPointF(0, h - 1), QPointF(w, h - 1));

    // Keep the left side calm so the display type stays readable.
    QLinearGradient scrim(0, 0, w, 0);
    scrim.setColorAt(0.0, QColor(14, 33, 28, 245));
    scrim.setColorAt(0.58, QColor(14, 33, 28, 190));
    scrim.setColorAt(1.0, QColor(14, 33, 28, 0));
    painter.fillRect(rect(), scrim);
}
