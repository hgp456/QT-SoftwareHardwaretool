#include "taskinputpanel.h"
#include "theme.h"

#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QBrush>
#include <QColor>
#include <QComboBox>
#include <QFile>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStringList>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include <algorithm>

namespace {

void setItem(QTableWidget *table, int row, int column, const QString &text, bool editable = true)
{
    QTableWidgetItem *item = table->item(row, column);
    if (!item) {
        item = new QTableWidgetItem;
        table->setItem(row, column, item);
    }
    item->setText(text);
    item->setTextAlignment(Qt::AlignCenter);
    Qt::ItemFlags flags = item->flags() | Qt::ItemIsSelectable | Qt::ItemIsEnabled;
    if (editable)
        flags |= Qt::ItemIsEditable;
    else
        flags &= ~Qt::ItemIsEditable;
    item->setFlags(flags);
}

QString matrixText(int value)
{
    return QString::number(value);
}

} // namespace

TaskInputPanel::TaskInputPanel(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("taskInputPanel"));
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(10);

    paramStrip_ = new QFrame(this);
    paramStrip_->setObjectName(QStringLiteral("paramStrip"));
    auto *stripLayout = new QVBoxLayout(paramStrip_);
    stripLayout->setContentsMargins(14, 10, 14, 10);
    stripLayout->setSpacing(8);

    auto *stripHeader = new QHBoxLayout;
    stripHeader->setContentsMargins(0, 0, 0, 0);
    stripHeader->setSpacing(8);
    stripHeader->addWidget(makePinStrip(5, paramStrip_));
    auto *section = new QLabel(QStringLiteral("任务集"), paramStrip_);
    section->setObjectName(QStringLiteral("sectionTitle"));
    stripHeader->addWidget(section);
    stripHeader->addStretch();
    countLabel_ = new QLabel(paramStrip_);
    countLabel_->setObjectName(QStringLiteral("countChip"));
    countLabel_->setText(QStringLiteral("0 个任务"));
    stripHeader->addWidget(countLabel_);
    stripLayout->addLayout(stripHeader);

    paramRow_ = new QHBoxLayout;
    paramRow_->setContentsMargins(0, 0, 0, 0);
    paramRow_->setSpacing(6);
    stripLayout->addLayout(paramRow_);
    root->addWidget(paramStrip_);

    coreCount_ = makeSpinTile(QStringLiteral("调度核心"), 1, 128, 2);
    fpgaCount_ = makeSpinTile(QStringLiteral("FPGA 通道"), 0, 128, 1);
    taskCount_ = makeSpinTile(QStringLiteral("任务数量"), 1, 256, 8);
    modulesNum_ = makeSpinTile(QStringLiteral("模块数量"), 1, 256, 3);
    maxTasks_ = makeSpinTile(QStringLiteral("模块最大任务数"), 1, 256, 4);
    areaConstraint_ = makeSpinTile(QStringLiteral("面积约束"), 0, 1000000, 0);
    countLabel_->setText(QStringLiteral("%1 个任务").arg(taskCount_.spin->value()));

    link_.frame = new QFrame(this);
    link_.frame->setProperty("tile", true);
    link_.frame->setMinimumWidth(118);
    auto *linkLayout = new QVBoxLayout(link_.frame);
    linkLayout->setContentsMargins(10, 8, 10, 8);
    linkLayout->setSpacing(2);
    auto *linkLabel = new QLabel(QStringLiteral("划分方式"), link_.frame);
    linkLabel->setObjectName(QStringLiteral("tileLabel"));
    linkLayout->addWidget(linkLabel);
    link_.combo = new QComboBox(link_.frame);
    link_.combo->setObjectName(QStringLiteral("paramValue"));
    link_.combo->addItem(QStringLiteral("单链接"), static_cast<int>(embedded::PartitionLink::Single));
    link_.combo->addItem(QStringLiteral("全链接"), static_cast<int>(embedded::PartitionLink::Full));
    link_.combo->addItem(QStringLiteral("均链接"), static_cast<int>(embedded::PartitionLink::Average));
    link_.combo->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    link_.combo->setMinimumWidth(92);
    linkLayout->addWidget(link_.combo);

    paramRow_->addWidget(coreCount_.frame);
    paramRow_->addWidget(fpgaCount_.frame);
    paramRow_->addWidget(taskCount_.frame);
    paramRow_->addWidget(areaConstraint_.frame);
    paramRow_->addWidget(modulesNum_.frame);
    paramRow_->addWidget(maxTasks_.frame);
    paramRow_->addWidget(link_.frame);
    paramRow_->addStretch();

    tabs_ = new QTabWidget(this);
    tabs_->setObjectName(QStringLiteral("inputTabs"));
    tabs_->setDocumentMode(true);
    tabs_->addTab(makeTaskTab(), QStringLiteral("任务参数"));
    tabs_->addTab(makeMatrixTab(), QStringLiteral("通信矩阵"));
    root->addWidget(tabs_, 1);

    connect(taskCount_.spin, &QSpinBox::valueChanged, this, [this](int value) {
        if (countLabel_)
            countLabel_->setText(QStringLiteral("%1 个任务").arg(value));
        resizeTables(value, true);
    });

    setMode(mode_);
}

TaskInputPanel::Tile TaskInputPanel::makeSpinTile(const QString &label, int minimum, int maximum, int value)
{
    Tile tile;
    tile.frame = new QFrame(this);
    tile.frame->setProperty("tile", true);

    auto *layout = new QVBoxLayout(tile.frame);
    layout->setContentsMargins(12, 8, 12, 8);
    layout->setSpacing(1);

    auto *caption = new QLabel(label, tile.frame);
    caption->setObjectName(QStringLiteral("tileLabel"));
    layout->addWidget(caption);

    tile.spin = new QSpinBox(tile.frame);
    tile.spin->setObjectName(QStringLiteral("paramValue"));
    tile.spin->setRange(minimum, maximum);
    tile.spin->setValue(value);
    tile.spin->setButtonSymbols(QAbstractSpinBox::NoButtons);
    tile.spin->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    tile.spin->setMinimumWidth(0);
    tile.spin->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    tile.spin->setCursor(Qt::IBeamCursor);
    tile.spin->setToolTip(QStringLiteral("点击数字直接编辑"));
    layout->addWidget(tile.spin);

    return tile;
}

QWidget *TaskInputPanel::makeTaskTab()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 10, 0, 0);
    layout->setSpacing(8);

    taskTable_ = new QTableWidget(page);
    taskTable_->setObjectName(QStringLiteral("taskTable"));
    taskTable_->setShowGrid(false);
    taskTable_->setAlternatingRowColors(true);
    taskTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    taskTable_->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked
                                | QAbstractItemView::EditKeyPressed);
    taskTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    taskTable_->horizontalHeader()->setHighlightSections(false);
    taskTable_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    taskTable_->setToolTip(QStringLiteral("双击单元格编辑"));
    taskTable_->verticalHeader()->setVisible(false);
    taskTable_->verticalHeader()->setDefaultSectionSize(34);
    taskTable_->setMinimumHeight(110);
    layout->addWidget(taskTable_, 1);

    return page;
}

QWidget *TaskInputPanel::makeMatrixTab()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 10, 0, 0);
    layout->setSpacing(8);

    matrixTable_ = new QTableWidget(page);
    matrixTable_->setObjectName(QStringLiteral("matrixTable"));
    matrixTable_->setShowGrid(false);
    matrixTable_->setAlternatingRowColors(false);
    matrixTable_->setSelectionBehavior(QAbstractItemView::SelectItems);
    matrixTable_->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked
                                  | QAbstractItemView::EditKeyPressed);
    matrixTable_->horizontalHeader()->setHighlightSections(false);
    matrixTable_->verticalHeader()->setFixedWidth(48);
    matrixTable_->verticalHeader()->setDefaultSectionSize(32);
    matrixTable_->setMinimumHeight(120);
    layout->addWidget(matrixTable_, 1);

    matrixHint_ = new QLabel(page);
    matrixHint_->setObjectName(QStringLiteral("mutedLabel"));
    matrixHint_->setWordWrap(true);
    layout->addWidget(matrixHint_);

    connect(matrixTable_, &QTableWidget::itemChanged, this, [this](QTableWidgetItem *item) {
        styleMatrixCell(item);
    });

    return page;
}

void TaskInputPanel::setMode(embedded::InputMode mode)
{
    mode_ = mode;
    updateVisibility();
}

void TaskInputPanel::updateVisibility()
{
    const bool taskPriority = mode_ == embedded::InputMode::TaskPriority;
    const bool multiProcessor = mode_ == embedded::InputMode::MultiProcessor;
    const bool modulePartition = mode_ == embedded::InputMode::ModulePartition;
    const bool graphPartition = mode_ == embedded::InputMode::GraphPartition;
    const bool hardwareSoftware = mode_ == embedded::InputMode::HardwareSoftware;
    const bool hasTaskTable = taskPriority || multiProcessor || hardwareSoftware;

    coreCount_.frame->setVisible(multiProcessor || hardwareSoftware);
    fpgaCount_.frame->setVisible(hardwareSoftware);
    areaConstraint_.frame->setVisible(hardwareSoftware);
    modulesNum_.frame->setVisible(modulePartition);
    maxTasks_.frame->setVisible(modulePartition);
    link_.frame->setVisible(modulePartition);

    tabs_->setTabVisible(0, hasTaskTable);
    if (!hasTaskTable)
        tabs_->setCurrentIndex(1);

    if (hardwareSoftware) {
        taskTable_->setColumnCount(5);
        taskTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        taskTable_->setHorizontalHeaderLabels({QStringLiteral("任务"), QStringLiteral("软执行"),
                                               QStringLiteral("硬执行"), QStringLiteral("面积"),
                                               QStringLiteral("释放")});
        matrixHint_->setText(QStringLiteral("N×N 通信矩阵，0 表示无连接；修改任务数量会自动扩展。"));
    } else if (multiProcessor) {
        taskTable_->setColumnCount(3);
        taskTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        taskTable_->setHorizontalHeaderLabels({QStringLiteral("任务"), QStringLiteral("执行时间"),
                                               QStringLiteral("释放时间")});
        matrixHint_->setText(QStringLiteral("N×N 依赖矩阵，0 表示无依赖。"));
    } else if (taskPriority) {
        taskTable_->setColumnCount(3);
        taskTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        taskTable_->setHorizontalHeaderLabels({QStringLiteral("任务"), QStringLiteral("执行时间"),
                                               QStringLiteral("释放时间")});
        matrixHint_->setText(QStringLiteral("N×N 依赖矩阵，0 表示无依赖。"));
    } else if (modulePartition) {
        matrixHint_->setText(QStringLiteral("N×N 通信矩阵，0 表示无连接；用于单/全/均链接聚类。"));
    } else {
        matrixHint_->setText(QStringLiteral("N×N 通信矩阵，0 表示无连接；KL 会划分为两个集合。"));
    }

    resizeTables(taskCount_.spin->value(), false);
}

void TaskInputPanel::resizeTables(int count, bool preserve)
{
    const int rows = std::max(0, count);

    {
        const QSignalBlocker blocker(taskTable_);
        const int oldRows = taskTable_->rowCount();
        taskTable_->setRowCount(rows);
        for (int row = 0; row < rows; ++row) {
            if (!preserve || row >= oldRows) {
                for (int column = 0; column < taskTable_->columnCount(); ++column)
                    setItem(taskTable_, row, column, column == 0 ? QString::number(row + 1) : QStringLiteral("0"),
                            column != 0);
            }
            taskTable_->setVerticalHeaderItem(row, new QTableWidgetItem(QStringLiteral("T%1").arg(row + 1)));
        }
    }

    {
        const QSignalBlocker blocker(matrixTable_);
        const int oldRows = matrixTable_->rowCount();
        const int oldColumns = matrixTable_->columnCount();
        matrixTable_->setRowCount(rows);
        matrixTable_->setColumnCount(rows);

        for (int row = 0; row < rows; ++row) {
            matrixTable_->setVerticalHeaderItem(row, new QTableWidgetItem(QStringLiteral("T%1").arg(row + 1)));
            for (int column = 0; column < rows; ++column) {
                if (!preserve || row >= oldRows || column >= oldColumns)
                    setItem(matrixTable_, row, column, QStringLiteral("0"));
            }
        }

        QStringList headers;
        for (int column = 0; column < rows; ++column)
            headers << QStringLiteral("T%1").arg(column + 1);
        matrixTable_->setHorizontalHeaderLabels(headers);

        if (rows <= 12) {
            matrixTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        } else {
            matrixTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
            matrixTable_->horizontalHeader()->setDefaultSectionSize(42);
        }
    }

    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < rows; ++column)
            styleMatrixCell(matrixTable_->item(row, column));
    }
}

void TaskInputPanel::styleMatrixCell(QTableWidgetItem *item)
{
    if (!item)
        return;

    const QString text = item->text().trimmed();
    bool ok = true;
    const int value = text.isEmpty() ? 0 : text.toInt(&ok);

    if (!ok || value < 0) {
        item->setBackground(QColor(QStringLiteral("#FDECEA")));
        item->setForeground(QColor(QStringLiteral("#B3261E")));
        return;
    }

    if (value == 0) {
        item->setBackground(QColor(Qt::white));
        item->setForeground(QColor(QStringLiteral("#B8B1A1")));
    } else {
        item->setBackground(QColor(QStringLiteral("#E8F0FE")));
        item->setForeground(QColor(QStringLiteral("#1B2559")));
    }
}

int TaskInputPanel::readTaskValue(int row, int column, const QString &name, QString *error) const
{
    QTableWidgetItem *item = taskTable_->item(row, column);
    const QString text = item ? item->text().trimmed() : QString();
    if (text.isEmpty())
        return 0;

    bool ok = false;
    const int value = text.toInt(&ok);
    if (!ok || value < 0) {
        if (error)
            *error = QStringLiteral("第 %1 行的%2无效：“%3”").arg(row + 1).arg(name, text);
        return -1;
    }
    return value;
}

void TaskInputPanel::setValues(const embedded::TaskSet &taskSet)
{
    {
        const QSignalBlocker blocker(taskCount_.spin);
        taskCount_.spin->setValue(taskSet.taskCount);
    }
    if (taskSet.coreCount > 0)
        coreCount_.spin->setValue(taskSet.coreCount);
    fpgaCount_.spin->setValue(taskSet.fpgaCount);
    if (taskSet.modulesNum > 0)
        modulesNum_.spin->setValue(taskSet.modulesNum);
    if (taskSet.maxTasksPerModule > 0)
        maxTasks_.spin->setValue(taskSet.maxTasksPerModule);
    areaConstraint_.spin->setValue(taskSet.areaConstraint);
    setLink(taskSet.link);

    resizeTables(taskSet.taskCount, false);

    const QSignalBlocker taskBlocker(taskTable_);
    const QSignalBlocker matrixBlocker(matrixTable_);
    for (int row = 0; row < taskSet.taskCount; ++row) {
        if (mode_ == embedded::InputMode::HardwareSoftware) {
            setItem(taskTable_, row, 1, QString::number(taskSet.softExecTime[row]), true);
            setItem(taskTable_, row, 2, QString::number(taskSet.hardExecTime[row]), true);
            setItem(taskTable_, row, 3, QString::number(taskSet.hardwareArea[row]), true);
            setItem(taskTable_, row, 4, QString::number(taskSet.releaseTime[row]), true);
        } else if (mode_ == embedded::InputMode::TaskPriority || mode_ == embedded::InputMode::MultiProcessor) {
            setItem(taskTable_, row, 1, QString::number(taskSet.softExecTime[row]), true);
            setItem(taskTable_, row, 2, QString::number(taskSet.releaseTime[row]), true);
        }
    }

    for (int row = 0; row < taskSet.taskCount; ++row) {
        for (int column = 0; column < taskSet.taskCount; ++column)
            setItem(matrixTable_, row, column, matrixText(taskSet.communicationCost[row][column]));
    }

    for (int row = 0; row < taskSet.taskCount; ++row) {
        for (int column = 0; column < taskSet.taskCount; ++column)
            styleMatrixCell(matrixTable_->item(row, column));
    }
}

embedded::TaskSet TaskInputPanel::values(QString *error) const
{
    embedded::TaskSet taskSet;
    taskSet.taskCount = taskCount_.spin->value();
    taskSet.coreCount = coreCount_.spin->value();
    taskSet.fpgaCount = fpgaCount_.spin->value();
    taskSet.modulesNum = modulesNum_.spin->value();
    taskSet.maxTasksPerModule = maxTasks_.spin->value();
    taskSet.areaConstraint = areaConstraint_.spin->value();
    taskSet.link = link();

    const int n = taskSet.taskCount;

    if (mode_ == embedded::InputMode::HardwareSoftware) {
        taskSet.softExecTime.resize(n);
        taskSet.hardExecTime.resize(n);
        taskSet.hardwareArea.resize(n);
        taskSet.releaseTime.resize(n);
        for (int row = 0; row < n; ++row) {
            const int soft = readTaskValue(row, 1, QStringLiteral("软执行时间"), error);
            const int hard = readTaskValue(row, 2, QStringLiteral("硬执行时间"), error);
            const int area = readTaskValue(row, 3, QStringLiteral("面积"), error);
            const int release = readTaskValue(row, 4, QStringLiteral("释放时间"), error);
            if (soft < 0 || hard < 0 || area < 0 || release < 0)
                return {};
            taskSet.softExecTime[row] = soft;
            taskSet.hardExecTime[row] = hard;
            taskSet.hardwareArea[row] = area;
            taskSet.releaseTime[row] = release;
        }
    } else if (mode_ == embedded::InputMode::TaskPriority || mode_ == embedded::InputMode::MultiProcessor) {
        taskSet.softExecTime.resize(n);
        taskSet.releaseTime.resize(n);
        for (int row = 0; row < n; ++row) {
            const int exec = readTaskValue(row, 1, QStringLiteral("执行时间"), error);
            const int release = readTaskValue(row, 2, QStringLiteral("释放时间"), error);
            if (exec < 0 || release < 0)
                return {};
            taskSet.softExecTime[row] = exec;
            taskSet.releaseTime[row] = release;
        }
    }

    taskSet.communicationCost.assign(n, std::vector<int>(n, 0));
    for (int row = 0; row < n; ++row) {
        for (int column = 0; column < n; ++column) {
            QTableWidgetItem *item = matrixTable_->item(row, column);
            const QString text = item ? item->text().trimmed() : QString();
            if (text.isEmpty())
                continue;
            bool ok = false;
            const int value = text.toInt(&ok);
            if (!ok || value < 0) {
                if (error)
                    *error = QStringLiteral("通信矩阵第 %1 行第 %2 列无效：“%3”").arg(row + 1).arg(column + 1).arg(text);
                return {};
            }
            taskSet.communicationCost[row][column] = value;
        }
    }

    return taskSet;
}

bool TaskInputPanel::loadFile(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (error)
            *error = QStringLiteral("无法打开文件：%1\n%2").arg(path, file.errorString());
        return false;
    }

    const embedded::ParseResult parsed = embedded::parseTaskSetText(file.readAll().toStdString(), mode_);
    if (!parsed.ok) {
        if (error)
            *error = QString::fromStdString(parsed.error);
        return false;
    }
    setValues(parsed.data);
    return true;
}

void TaskInputPanel::clear()
{
    const QSignalBlocker taskBlocker(taskTable_);
    const QSignalBlocker matrixBlocker(matrixTable_);

    for (int row = 0; row < taskTable_->rowCount(); ++row) {
        for (int column = 1; column < taskTable_->columnCount(); ++column)
            setItem(taskTable_, row, column, QStringLiteral("0"));
    }
    for (int row = 0; row < matrixTable_->rowCount(); ++row) {
        for (int column = 0; column < matrixTable_->columnCount(); ++column)
            setItem(matrixTable_, row, column, QStringLiteral("0"));
    }
    for (int row = 0; row < matrixTable_->rowCount(); ++row) {
        for (int column = 0; column < matrixTable_->columnCount(); ++column)
            styleMatrixCell(matrixTable_->item(row, column));
    }
    areaConstraint_.spin->setValue(0);
}

embedded::PartitionLink TaskInputPanel::link() const
{
    return static_cast<embedded::PartitionLink>(link_.combo->currentData().toInt());
}

void TaskInputPanel::setLink(embedded::PartitionLink link)
{
    const int index = link_.combo->findData(static_cast<int>(link));
    if (index >= 0)
        link_.combo->setCurrentIndex(index);
}
