#ifndef EMBEDDED_TOOL_RESULTVIEW_H
#define EMBEDDED_TOOL_RESULTVIEW_H

#include "resultdata.h"

#include <QWidget>

class QLabel;
class QPlainTextEdit;
class QScrollArea;
class QSplitter;
class QResizeEvent;
class QTabWidget;
class QStackedWidget;
class GanttChartWidget;
class SvgGraphView;
class ResultSummary;

/** Unified result panel replacing the nine per-algorithm result windows. */
class ResultView : public QWidget
{
public:
    explicit ResultView(QWidget *parent = nullptr);

    void setResult(const ResultData &result);
    void setCompact(bool compact);
    void clear();

private:
    void exportText();
    void exportGraph();
    void exportGantt();
    void showDotSource();
    void fitGanttToWidth();
    void adjustTextHeight();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:

    QLabel *titleLabel_ = nullptr;
    QLabel *subtitleLabel_ = nullptr;
    QLabel *statusChip_ = nullptr;
    QLabel *consoleMeta_ = nullptr;
    QStackedWidget *stack_ = nullptr;
    QSplitter *content_ = nullptr;
    QTabWidget *tabs_ = nullptr;
    QPlainTextEdit *textEdit_ = nullptr;
    QStackedWidget *textStack_ = nullptr;
    ResultSummary *summaryView_ = nullptr;
    QWidget *textPanel_ = nullptr;
    SvgGraphView *graphView_ = nullptr;
    GanttChartWidget *ganttWidget_ = nullptr;
    QScrollArea *ganttScroll_ = nullptr;
    QLabel *graphStatus_ = nullptr;
    QWidget *graphPage_ = nullptr;
    QWidget *ganttPage_ = nullptr;

    ResultData result_;
    bool graphRendered_ = false;
    bool compact_ = false;
};

#endif // EMBEDDED_TOOL_RESULTVIEW_H
