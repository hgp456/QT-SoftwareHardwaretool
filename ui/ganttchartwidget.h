#ifndef EMBEDDED_TOOL_GANTTCHARTWIDGET_H
#define EMBEDDED_TOOL_GANTTCHARTWIDGET_H

#include "ganttdata.h"

#include <QWidget>

/** Native Qt Gantt chart: no Python / matplotlib dependency required. */
class GanttChartWidget : public QWidget
{
public:
    explicit GanttChartWidget(QWidget *parent = nullptr);

    void setData(const GanttChartData &data);
    const GanttChartData &data() const { return data_; }

    void setZoom(double zoom);
    double zoom() const { return pixelsPerUnit_; }

    bool savePng(const QString &path) const;
    bool saveSvg(const QString &path) const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int rowHeight() const;
    QRectF chartRect() const;
    double effectivePixelsPerUnit() const;

    GanttChartData data_;
    double pixelsPerUnit_ = 28.0;
};

#endif // EMBEDDED_TOOL_GANTTCHARTWIDGET_H
