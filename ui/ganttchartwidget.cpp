#include "ganttchartwidget.h"

#include <QFontMetrics>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QSvgGenerator>

#include <algorithm>
#include <cmath>

namespace {

constexpr int kLeftMargin = 118;
constexpr int kTopMargin = 48;
constexpr int kRightMargin = 28;
constexpr int kBottomMargin = 34;
constexpr int kRowHeight = 42;

const QColor kSoftwareColor(0xF0, 0xA0, 0x4B);
const QColor kHardwareColor(0xE0, 0x52, 0x52);
const QColor kGridColor(0xDF, 0xE4, 0xEA);
const QColor kRowColor(0xF8, 0xFA, 0xFC);
const QColor kTextColor(0x2C, 0x3E, 0x50);

int chooseTickStep(int endTime, double plotWidth)
{
    const int maxTicks = std::max(2, static_cast<int>(plotWidth / 56.0));
    const int rough = std::max(1, (endTime + maxTicks - 1) / maxTicks);
    int magnitude = 1;
    while (magnitude * 10 <= rough)
        magnitude *= 10;
    for (int multiplier : {1, 2, 5, 10}) {
        if (magnitude * multiplier >= rough)
            return magnitude * multiplier;
    }
    return magnitude * 10;
}

} // namespace

GanttChartWidget::GanttChartWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(180, 160);
    setAutoFillBackground(false);
}

void GanttChartWidget::setData(const GanttChartData &data)
{
    data_ = data;
    updateGeometry();
    resize(sizeHint());
    update();
}

void GanttChartWidget::setZoom(double zoom)
{
    const double clamped = std::clamp(zoom, 2.0, 120.0);
    if (qFuzzyCompare(clamped, pixelsPerUnit_))
        return;
    pixelsPerUnit_ = clamped;
    updateGeometry();
    resize(sizeHint());
    update();
}

int GanttChartWidget::rowHeight() const
{
    return kRowHeight;
}

double GanttChartWidget::effectivePixelsPerUnit() const
{
    const int rows = std::max(1, static_cast<int>(data_.resources.size()));
    Q_UNUSED(rows);
    return pixelsPerUnit_;
}

QRectF GanttChartWidget::chartRect() const
{
    const double width = std::max(1, data_.endTime) * effectivePixelsPerUnit();
    const int rows = std::max(1, static_cast<int>(data_.resources.size()));
    return QRectF(kLeftMargin, kTopMargin, width, rows * rowHeight());
}

QSize GanttChartWidget::sizeHint() const
{
    const int rows = std::max(1, static_cast<int>(data_.resources.size()));
    const double width = std::max(1, data_.endTime) * pixelsPerUnit_;
    return QSize(static_cast<int>(kLeftMargin + width + kRightMargin),
                 kTopMargin + rows * rowHeight() + kBottomMargin);
}

QSize GanttChartWidget::minimumSizeHint() const
{
    return QSize(180, kTopMargin + rowHeight() + kBottomMargin);
}

void GanttChartWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), Qt::white);

    if (data_.resources.isEmpty() || data_.tasks.empty()) {
        painter.setPen(kTextColor);
        painter.drawText(rect(), Qt::AlignCenter, QStringLiteral("暂无调度数据"));
        return;
    }

    const int rows = static_cast<int>(data_.resources.size());
    const QRectF chart = chartRect();
    const double px = effectivePixelsPerUnit();
    const int step = chooseTickStep(std::max(1, data_.endTime), chart.width());

    QFont labelFont = font();
    labelFont.setPointSizeF(std::max(9.0, labelFont.pointSizeF()));
    painter.setFont(labelFont);
    const QFontMetrics metrics(labelFont);

    // Row backgrounds.
    for (int row = 0; row < rows; ++row) {
        const QRectF rowRect(kLeftMargin, kTopMargin + row * rowHeight(), chart.width(), rowHeight());
        if (row % 2 == 0)
            painter.fillRect(rowRect, kRowColor);
        painter.setPen(kGridColor);
        painter.drawLine(QPointF(kLeftMargin, rowRect.bottom()), QPointF(chart.right(), rowRect.bottom()));
    }

    // Time grid and labels.
    painter.setPen(kGridColor);
    const int end = std::max(1, data_.endTime);
    for (int value = 0; value <= end; value += step) {
        const double x = kLeftMargin + value * px;
        painter.drawLine(QPointF(x, kTopMargin), QPointF(x, chart.bottom()));
        painter.setPen(kTextColor);
        painter.drawText(QRectF(x - 30, 8, 60, 22), Qt::AlignCenter, QString::number(value));
        painter.setPen(kGridColor);
    }

    // Axis.
    painter.setPen(QColor(0x99, 0xA6, 0xB2));
    painter.drawLine(QPointF(kLeftMargin, kTopMargin), QPointF(kLeftMargin, chart.bottom()));
    painter.drawLine(QPointF(kLeftMargin, chart.bottom()), QPointF(chart.right(), chart.bottom()));

    // Resource labels.
    for (int row = 0; row < rows; ++row) {
        const QString label = metrics.elidedText(data_.resources.at(row), Qt::ElideRight, kLeftMargin - 16);
        painter.setPen(kTextColor);
        painter.drawText(QRectF(8, kTopMargin + row * rowHeight(), kLeftMargin - 16, rowHeight()),
                         Qt::AlignVCenter | Qt::AlignRight, label);
    }

    // Task bars.
    const double barHeight = rowHeight() * 0.56;
    for (const GanttTask &task : data_.tasks) {
        if (task.row < 0 || task.row >= rows)
            continue;

        const double x = kLeftMargin + task.start * px;
        const double width = std::max(3.0, task.duration * px);
        const double y = kTopMargin + task.row * rowHeight() + (rowHeight() - barHeight) / 2.0;
        const QRectF bar(x, y, width, barHeight);

        const QColor base = task.hardware ? kHardwareColor : kSoftwareColor;
        painter.setPen(QPen(base.darker(125), 1.0));
        painter.setBrush(base);
        painter.drawRoundedRect(bar, 4.0, 4.0);

        const QString text = QStringLiteral("τ%1").arg(task.taskNumber);
        if (metrics.horizontalAdvance(text) + 8 <= width) {
            painter.setPen(Qt::white);
            painter.drawText(bar, Qt::AlignCenter, text);
        }
    }

    // Legend (hidden when the chart is too narrow to avoid covering ticks).
    if (width() >= 380) {
        const QRectF legend(width() - 190, 10, 180, 22);
        painter.setPen(Qt::NoPen);
        painter.setBrush(kSoftwareColor);
        painter.drawRoundedRect(QRectF(legend.left(), legend.top() + 5, 14, 12), 2, 2);
        painter.setBrush(kHardwareColor);
        painter.drawRoundedRect(QRectF(legend.left() + 88, legend.top() + 5, 14, 12), 2, 2);
        painter.setPen(kTextColor);
        painter.drawText(QRectF(legend.left() + 18, legend.top(), 68, 22), Qt::AlignVCenter, QStringLiteral("软件"));
        painter.drawText(QRectF(legend.left() + 106, legend.top(), 68, 22), Qt::AlignVCenter, QStringLiteral("硬件"));
    }
}

bool GanttChartWidget::savePng(const QString &path) const
{
    QImage image(size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::white);
    {
        QPainter painter(&image);
        const_cast<GanttChartWidget *>(this)->render(&painter);
    }
    return image.save(path, "PNG");
}

bool GanttChartWidget::saveSvg(const QString &path) const
{
    QSvgGenerator generator;
    generator.setFileName(path);
    generator.setSize(size());
    generator.setViewBox(QRect(QPoint(0, 0), size()));
    generator.setTitle(QStringLiteral("调度甘特图"));
    generator.setDescription(QStringLiteral("Generated by 智能嵌入式系统课程工具"));

    QPainter painter(&generator);
    const_cast<GanttChartWidget *>(this)->render(&painter);
    return true;
}
