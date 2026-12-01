#ifndef EMBEDDED_TOOL_SVGGRAPHVIEW_H
#define EMBEDDED_TOOL_SVGGRAPHVIEW_H

#include <QByteArray>
#include <QGraphicsView>

class QGraphicsScene;
class QGraphicsSvgItem;
class QSvgRenderer;
class QWheelEvent;
class QResizeEvent;
class QShowEvent;
class QPainter;

/** QGraphicsView with wheel zoom, fit-to-window and SVG export support. */
class SvgGraphView : public QGraphicsView
{
public:
    explicit SvgGraphView(QWidget *parent = nullptr);
    ~SvgGraphView() override;

    bool loadSvg(const QByteArray &svg, QString *error = nullptr);
    void clearSvg();
    const QByteArray &svgData() const { return svgData_; }
    bool hasSvg() const { return renderer_ != nullptr; }

    void zoomIn();
    void zoomOut();
    void fitToView();

protected:
    void wheelEvent(QWheelEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void drawBackground(QPainter *painter, const QRectF &rect) override;

private:
    void applyZoom(double factor);
    void fitIfNeeded();

    QGraphicsScene *scene_ = nullptr;
    QGraphicsSvgItem *item_ = nullptr;
    QSvgRenderer *renderer_ = nullptr;
    QByteArray svgData_;
    double zoom_ = 1.0;
    bool autoFit_ = true;
};

#endif // EMBEDDED_TOOL_SVGGRAPHVIEW_H
