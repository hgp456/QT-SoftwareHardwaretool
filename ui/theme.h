#ifndef EMBEDDED_TOOL_THEME_H
#define EMBEDDED_TOOL_THEME_H

#include <QColor>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QWidget>

/** Very small elevation used by paper cards and floating panels. */
inline void applySoftShadow(QWidget *widget, int blurRadius = 24, int yOffset = 6,
                            const QColor &color = QColor(23, 33, 29, 20))
{
    if (!widget)
        return;
    auto *effect = new QGraphicsDropShadowEffect(widget);
    effect->setBlurRadius(blurRadius);
    effect->setOffset(0, yOffset);
    effect->setColor(color);
    widget->setGraphicsEffect(effect);
}

/** The little pin-header strip used as the product's signature mark. */
inline QWidget *makePinStrip(int count, QWidget *parent = nullptr)
{
    auto *strip = new QWidget(parent);
    auto *layout = new QHBoxLayout(strip);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(3);
    for (int i = 0; i < count; ++i) {
        auto *pad = new QFrame(strip);
        pad->setProperty("pinPad", true);
        pad->setFixedSize(7, 7);
        layout->addWidget(pad);
    }
    strip->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    return strip;
}

#endif // EMBEDDED_TOOL_THEME_H
