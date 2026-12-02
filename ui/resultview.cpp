#include "resultview.h"

#include "ganttchartwidget.h"
#include "graphvizhelper.h"
#include "resultsummary.h"
#include "svggraphview.h"
#include "theme.h"

#include <QApplication>
#include <QClipboard>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSplitter>
#include <QStackedWidget>
#include <QButtonGroup>
#include <QStyle>
#include <QTabWidget>
#include <QTimer>
#include <QTextStream>
#include <QVBoxLayout>

#include <algorithm>

namespace {

QPushButton *makeButton(const QString &text, QWidget *parent = nullptr)
{
    auto *button = new QPushButton(text, parent);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

} // namespace

ResultView::ResultView(QWidget *parent)
    : QWidget(parent)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 14, 18, 14);
    root->setSpacing(10);

    auto *header = new QHBoxLayout;
    auto *titles = new QVBoxLayout;
    titles->setSpacing(2);
    auto *titleRow = new QHBoxLayout;
    titleRow->setSpacing(10);
    titleLabel_ = new QLabel(tr("运行结果"), this);
    titleLabel_->setObjectName("resultTitle");
    statusChip_ = new QLabel(tr("等待运行"), this);
    statusChip_->setObjectName(QStringLiteral("statusChip"));
    statusChip_->setProperty("state", QStringLiteral("idle"));
    titleRow->addWidget(titleLabel_);
    titleRow->addWidget(statusChip_);
    titleRow->addStretch();
    titles->addLayout(titleRow);
    subtitleLabel_ = new QLabel(tr("导入或填写任务数据后点击“运行”"), this);
    subtitleLabel_->setObjectName("mutedLabel");
    titles->addWidget(subtitleLabel_);
    header->addLayout(titles);
    header->addStretch();
    root->addLayout(header);

    auto *toolbar = new QHBoxLayout;
    toolbar->setContentsMargins(0, 0, 0, 0);
    toolbar->setSpacing(8);
    auto *exportTextButton = makeButton(tr("导出结果"), this);
    auto *exportGraphButton = makeButton(tr("导出关系图"), this);
    auto *exportGanttButton = makeButton(tr("导出甘特图"), this);
    for (QPushButton *button : {exportTextButton, exportGraphButton, exportGanttButton})
        button->setProperty("role", QStringLiteral("ghost"));
    toolbar->addStretch();
    toolbar->addWidget(exportTextButton);
    toolbar->addWidget(exportGraphButton);
    toolbar->addWidget(exportGanttButton);
    root->addLayout(toolbar);

    stack_ = new QStackedWidget(this);
    root->addWidget(stack_, 1);

    auto *placeholder = new QWidget(this);
    auto *placeholderLayout = new QVBoxLayout(placeholder);
    placeholderLayout->setAlignment(Qt::AlignCenter);
    placeholderLayout->setSpacing(10);
    auto *emptyIcon = new QLabel(QStringLiteral("◎"), placeholder);
    emptyIcon->setObjectName(QStringLiteral("emptyIcon"));
    emptyIcon->setAlignment(Qt::AlignCenter);
    placeholderLayout->addWidget(emptyIcon);
    auto *placeholderText = new QLabel(tr("运行算法后，文本结果、任务关系图和甘特图会显示在这里。"), placeholder);
    placeholderText->setAlignment(Qt::AlignCenter);
    placeholderText->setObjectName("placeholderLabel");
    placeholderText->setWordWrap(true);
    placeholderLayout->addWidget(placeholderText);
    stack_->addWidget(placeholder);

    content_ = new QSplitter(Qt::Vertical, this);
    content_->setChildrenCollapsible(false);

    textPanel_ = new QWidget(content_);
    textPanel_->setObjectName(QStringLiteral("consolePanel"));
    auto *textLayout = new QVBoxLayout(textPanel_);
    textLayout->setContentsMargins(14, 10, 14, 12);
    textLayout->setSpacing(8);
    auto *outputRow = new QHBoxLayout;
    outputRow->setContentsMargins(0, 0, 0, 0);
    outputRow->setSpacing(8);
    outputRow->addWidget(makePinStrip(4, textPanel_));
    auto *outputLabel = new QLabel(QStringLiteral("OUTPUT / 文本结果"), textPanel_);
    outputLabel->setObjectName(QStringLiteral("panelLabel"));
    outputRow->addWidget(outputLabel);
    outputRow->addStretch();
    consoleMeta_ = new QLabel(QStringLiteral("0 行"), textPanel_);
    consoleMeta_->setObjectName(QStringLiteral("consoleMeta"));
    outputRow->addWidget(consoleMeta_);
    auto *copyButton = new QPushButton(QStringLiteral("复制"), textPanel_);
    copyButton->setObjectName(QStringLiteral("consoleButton"));
    copyButton->setCursor(Qt::PointingHandCursor);
    outputRow->addWidget(copyButton);
    textLayout->addLayout(outputRow);

    auto *viewToggle = new QButtonGroup(textPanel_);
    auto *structuredButton = new QPushButton(QStringLiteral("结构化"), textPanel_);
    auto *rawButton = new QPushButton(QStringLiteral("原文"), textPanel_);
    for (QPushButton *button : {structuredButton, rawButton}) {
        button->setObjectName(QStringLiteral("consoleToggle"));
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        viewToggle->addButton(button);
    }
    structuredButton->setChecked(true);
    outputRow->addWidget(structuredButton);
    outputRow->addWidget(rawButton);
    outputRow->addSpacing(6);

    textStack_ = new QStackedWidget(textPanel_);
    summaryView_ = new ResultSummary(textStack_);
    textEdit_ = new QPlainTextEdit(textStack_);
    textEdit_->setReadOnly(true);
    textEdit_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    textEdit_->setObjectName("resultText");
    textEdit_->setLineWrapMode(QPlainTextEdit::NoWrap);
    textEdit_->setMinimumHeight(140);
    textStack_->addWidget(summaryView_);
    textStack_->addWidget(textEdit_);
    textLayout->addWidget(textStack_, 1);
    connect(structuredButton, &QPushButton::toggled, this, [this](bool on) {
        if (on)
            textStack_->setCurrentWidget(summaryView_);
    });
    connect(rawButton, &QPushButton::toggled, this, [this](bool on) {
        if (on)
            textStack_->setCurrentWidget(textEdit_);
    });
    textPanel_->setMinimumHeight(160);
    textPanel_->setMaximumHeight(360);
    content_->addWidget(textPanel_);

    tabs_ = new QTabWidget(content_);
    tabs_->setDocumentMode(true);
    content_->addWidget(tabs_);
    content_->setStretchFactor(0, 0);
    content_->setStretchFactor(1, 1);
    content_->setSizes({300, 460});
    stack_->addWidget(content_);

    // Graph page.
    graphPage_ = new QWidget(tabs_);
    auto *graphLayout = new QVBoxLayout(graphPage_);
    graphLayout->setContentsMargins(0, 0, 0, 0);
    graphLayout->setSpacing(6);

    auto *graphTools = new QHBoxLayout;
    graphTools->setContentsMargins(0, 0, 0, 0);
    auto *zoomOut = makeButton(tr("−"), graphPage_);
    zoomOut->setToolTip(tr("缩小"));
    zoomOut->setFixedWidth(34);
    auto *zoomIn = makeButton(tr("+"), graphPage_);
    zoomIn->setToolTip(tr("放大"));
    zoomIn->setFixedWidth(34);
    auto *fit = makeButton(tr("适应"), graphPage_);
    fit->setToolTip(tr("适应窗口"));
    auto *dotSource = makeButton(tr("DOT"), graphPage_);
    dotSource->setToolTip(tr("查看 Graphviz DOT 源"));
    graphTools->addWidget(zoomOut);
    graphTools->addWidget(zoomIn);
    graphTools->addWidget(fit);
    graphTools->addStretch();
    graphTools->addWidget(dotSource);
    graphLayout->addLayout(graphTools);

    graphStatus_ = new QLabel(graphPage_);
    graphStatus_->setObjectName("errorLabel");
    graphStatus_->setWordWrap(true);
    graphStatus_->hide();
    graphLayout->addWidget(graphStatus_);

    graphView_ = new SvgGraphView(graphPage_);
    graphLayout->addWidget(graphView_, 1);
    tabs_->addTab(graphPage_, tr("任务关系图"));

    // Gantt page.
    ganttPage_ = new QWidget(tabs_);
    auto *ganttLayout = new QVBoxLayout(ganttPage_);
    ganttLayout->setContentsMargins(0, 0, 0, 0);
    ganttLayout->setSpacing(6);

    auto *ganttTools = new QHBoxLayout;
    ganttTools->setContentsMargins(0, 0, 0, 0);
    auto *ganttZoomOut = makeButton(tr("缩小"), ganttPage_);
    auto *ganttZoomIn = makeButton(tr("放大"), ganttPage_);
    auto *ganttFit = makeButton(tr("适应"), ganttPage_);
    ganttFit->setToolTip(tr("适应窗口宽度"));
    ganttTools->addWidget(ganttZoomOut);
    ganttTools->addWidget(ganttZoomIn);
    ganttTools->addWidget(ganttFit);
    ganttTools->addStretch();
    ganttLayout->addLayout(ganttTools);

    ganttScroll_ = new QScrollArea(ganttPage_);
    ganttScroll_->setWidgetResizable(false);
    ganttScroll_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    ganttScroll_->setFrameShape(QFrame::NoFrame);
    ganttWidget_ = new GanttChartWidget(ganttScroll_);
    ganttScroll_->setWidget(ganttWidget_);
    ganttLayout->addWidget(ganttScroll_, 1);
    tabs_->addTab(ganttPage_, tr("调度甘特图"));

    connect(zoomIn, &QPushButton::clicked, graphView_, &SvgGraphView::zoomIn);
    connect(zoomOut, &QPushButton::clicked, graphView_, &SvgGraphView::zoomOut);
    connect(fit, &QPushButton::clicked, graphView_, &SvgGraphView::fitToView);
    connect(dotSource, &QPushButton::clicked, this, [this] { showDotSource(); });

    connect(ganttZoomIn, &QPushButton::clicked, this, [this] {
        ganttWidget_->setZoom(ganttWidget_->zoom() * 1.25);
    });
    connect(ganttZoomOut, &QPushButton::clicked, this, [this] {
        ganttWidget_->setZoom(ganttWidget_->zoom() / 1.25);
    });
    connect(ganttFit, &QPushButton::clicked, this, &ResultView::fitGanttToWidth);

    connect(tabs_, &QTabWidget::currentChanged, this, [this](int index) {
        if (index == 0)
            graphView_->fitToView();
        if (index == 1)
            fitGanttToWidth();
    });

    connect(copyButton, &QPushButton::clicked, this, [this] {
        QApplication::clipboard()->setText(result_.text);
    });

    connect(exportTextButton, &QPushButton::clicked, this, &ResultView::exportText);
    connect(exportGraphButton, &QPushButton::clicked, this, &ResultView::exportGraph);
    connect(exportGanttButton, &QPushButton::clicked, this, &ResultView::exportGantt);

    tabs_->setTabVisible(1, false);
    stack_->setCurrentIndex(0);
}

void ResultView::setResult(const ResultData &result)
{
    result_ = result;
    graphRendered_ = false;

    titleLabel_->setText(result.title.isEmpty() ? tr("运行结果") : result.title);
    subtitleLabel_->setText(tr("算法运行完成"));
    statusChip_->setText(tr("已完成"));
    statusChip_->setProperty("state", QStringLiteral("done"));
    statusChip_->style()->unpolish(statusChip_);
    statusChip_->style()->polish(statusChip_);
    const QString rawText = result.text.isEmpty() ? tr("（该算法没有返回文本结果）") : result.text;
    textEdit_->setPlainText(rawText);
    summaryView_->setText(rawText);
    consoleMeta_->setText(tr("%1 行").arg(result.text.isEmpty() ? 0 : result.text.count(QLatin1Char('\n')) + 1));
    QTimer::singleShot(0, this, [this] {
        adjustTextHeight();
        graphView_->fitToView();
        fitGanttToWidth();
    });

    graphStatus_->hide();
    graphStatus_->clear();

    if (result.hasGraph()) {
        const DotRenderResult rendered = renderDot(result.graph.dotSource);
        if (rendered.ok) {
            QString error;
            if (!graphView_->loadSvg(rendered.svg, &error)) {
                graphStatus_->setText(tr("关系图渲染失败：%1").arg(error));
                graphStatus_->show();
            } else {
                graphRendered_ = true;
            }
        } else {
            graphStatus_->setText(tr("关系图渲染失败：%1").arg(rendered.error));
            graphStatus_->show();
        }
    } else {
        graphView_->clearSvg();
        graphStatus_->setText(tr("该算法没有任务关系图。"));
        graphStatus_->show();
    }

    ganttWidget_->setData(result.gantt);
    tabs_->setTabVisible(1, result.hasGantt());
    tabs_->setCurrentIndex(0);
    stack_->setCurrentIndex(1);
    QTimer::singleShot(0, this, [this] {
        graphView_->fitToView();
        fitGanttToWidth();
    });
}

void ResultView::clear()
{
    result_ = {};
    graphRendered_ = false;
    graphView_->clearSvg();
    ganttWidget_->setData({});
    textEdit_->clear();
    summaryView_->clear();
    consoleMeta_->setText(tr("0 行"));
    titleLabel_->setText(tr("运行结果"));
    subtitleLabel_->setText(tr("导入或填写任务数据后点击“运行”"));
    statusChip_->setText(tr("等待运行"));
    statusChip_->setProperty("state", QStringLiteral("idle"));
    statusChip_->style()->unpolish(statusChip_);
    statusChip_->style()->polish(statusChip_);
    stack_->setCurrentIndex(0);
}

void ResultView::exportText()
{
    if (result_.text.isEmpty()) {
        QMessageBox::information(this, tr("导出结果"), tr("当前没有可导出的文本结果。"));
        return;
    }

    const QString path = QFileDialog::getSaveFileName(this, tr("导出文本结果"), QStringLiteral("result.txt"),
                                                      tr("文本文件 (*.txt)"));
    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, tr("导出失败"), file.errorString());
        return;
    }
    QTextStream stream(&file);
    stream << result_.text;
}

void ResultView::exportGraph()
{
    if (!graphRendered_ || graphView_->svgData().isEmpty()) {
        QMessageBox::information(this, tr("导出关系图"), tr("当前没有可导出的关系图。"));
        return;
    }

    const QString path = QFileDialog::getSaveFileName(this, tr("导出关系图"), QStringLiteral("graph.svg"),
                                                      tr("SVG 图片 (*.svg)"));
    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, tr("导出失败"), file.errorString());
        return;
    }
    file.write(graphView_->svgData());
}

void ResultView::exportGantt()
{
    if (!result_.hasGantt()) {
        QMessageBox::information(this, tr("导出甘特图"), tr("当前没有甘特图数据。"));
        return;
    }

    const QString path = QFileDialog::getSaveFileName(this, tr("导出甘特图"), QStringLiteral("gantt.png"),
                                                      tr("PNG 图片 (*.png);;SVG 图片 (*.svg)"));
    if (path.isEmpty())
        return;

    const bool ok = path.endsWith(QStringLiteral(".svg"), Qt::CaseInsensitive)
                        ? ganttWidget_->saveSvg(path)
                        : ganttWidget_->savePng(path);
    if (!ok)
        QMessageBox::warning(this, tr("导出失败"), tr("无法写入图片文件。"));
}

void ResultView::setCompact(bool compact)
{
    if (compact_ == compact)
        return;
    compact_ = compact;
    QTimer::singleShot(0, this, [this] { adjustTextHeight(); });
}

void ResultView::adjustTextHeight()
{
    if (!content_)
        return;
    const int maxHeight = compact_ ? 230 : 420;
    const int height = qBound(160, summaryView_->preferredHeight() + 52, maxHeight);
    content_->setSizes({height, qMax(200, content_->height() - height)});
}

void ResultView::fitGanttToWidth()
{
    if (!result_.hasGantt())
        return;
    const int available = ganttScroll_->viewport()->width() - 12;
    const int endTime = std::max(1, result_.gantt.endTime);
    if (available <= 60) {
        QTimer::singleShot(60, this, &ResultView::fitGanttToWidth);
        return;
    }
    // Left/right margins are part of the widget width, so subtract them.
    const int plotWidth = std::max(40, available - 150);
    ganttWidget_->setZoom(static_cast<double>(plotWidth) / endTime);
}

void ResultView::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (content_->width() > 700)
        content_->setSizes({180, 600});
    else
        content_->setSizes({300, 460});
    QTimer::singleShot(0, this, [this] {
        graphView_->fitToView();
        fitGanttToWidth();
    });
}

void ResultView::showDotSource()
{
    if (result_.graph.dotSource.isEmpty()) {
        QMessageBox::information(this, tr("DOT 源"), tr("当前没有任务关系图数据。"));
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle(tr("Graphviz DOT 源"));
    dialog.resize(760, 560);
    auto *layout = new QVBoxLayout(&dialog);
    auto *editor = new QPlainTextEdit(&dialog);
    editor->setReadOnly(true);
    editor->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    editor->setPlainText(result_.graph.dotSource);
    layout->addWidget(editor);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    dialog.exec();
}
