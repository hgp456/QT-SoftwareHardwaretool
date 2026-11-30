#ifndef EMBEDDED_TOOL_RESULTVIEW_H
#define EMBEDDED_TOOL_RESULTVIEW_H

#include "resultdata.h"

#include <QWidget>

class QLabel;
class QPlainTextEdit;
class QScrollArea;
class QTabWidget;
class QStackedWidget;
class GanttChartWidget;
class SvgGraphView;

/** Unified result panel replacing the nine per-algorithm result windows. */
class ResultView : public QWidget
{
public:
    explicit ResultView(QWidget *parent = nullptr);

    void setResult(const ResultData &result);
    void clear();

private:
    void exportText();
    void exportGraph();
    void exportGantt();
    void showDotSource();

    QLabel *titleLabel_ = nullptr;
    QLabel *subtitleLabel_ = nullptr;
    QStackedWidget *stack_ = nullptr;
    QTabWidget *tabs_ = nullptr;
    QPlainTextEdit *textEdit_ = nullptr;
    SvgGraphView *graphView_ = nullptr;
    GanttChartWidget *ganttWidget_ = nullptr;
    QScrollArea *ganttScroll_ = nullptr;
    QLabel *graphStatus_ = nullptr;
    QWidget *graphPage_ = nullptr;
    QWidget *ganttPage_ = nullptr;

    ResultData result_;
    bool graphRendered_ = false;
};

#endif // EMBEDDED_TOOL_RESULTVIEW_H
