#include "taskinputpanel.h"

#include <QComboBox>
#include <QFile>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QTextCursor>
#include <QPlainTextEdit>
#include <QRegularExpression>
#include <QSpinBox>
#include <QVBoxLayout>

#include <algorithm>

namespace {

QString joinInts(const std::vector<int> &values)
{
    QStringList parts;
    parts.reserve(static_cast<int>(values.size()));
    for (int value : values)
        parts << QString::number(value);
    return parts.join(QStringLiteral(", "));
}

QString formatMatrix(const std::vector<std::vector<int>> &matrix)
{
    QStringList rows;
    rows.reserve(static_cast<int>(matrix.size()));
    for (const auto &row : matrix) {
        QStringList values;
        values.reserve(static_cast<int>(row.size()));
        for (int value : row)
            values << QString::number(value);
        rows << values.join(QStringLiteral(","));
    }
    return rows.join(QLatin1Char('\n'));
}

bool parseIntList(const QString &text, int expected, const QString &name,
                  std::vector<int> *values, QString *error, bool optional = false)
{
    static const QRegularExpression separator(QStringLiteral("[,\\s]+"));
    values->clear();

    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        if (optional) {
            values->assign(static_cast<std::size_t>(std::max(0, expected)), 0);
            return true;
        }
        *error = QStringLiteral("请输入%1").arg(name);
        return false;
    }

    const QStringList tokens = trimmed.split(separator, Qt::SkipEmptyParts);
    values->reserve(tokens.size());
    for (const QString &token : tokens) {
        bool ok = false;
        const int value = token.toInt(&ok);
        if (!ok || value < 0) {
            *error = QStringLiteral("%1中包含无效数值“%2”").arg(name, token);
            return false;
        }
        values->push_back(value);
    }

    if (expected > 0 && static_cast<int>(values->size()) != expected) {
        *error = QStringLiteral("%1应有 %2 个值，当前为 %3 个").arg(name).arg(expected).arg(values->size());
        return false;
    }
    return true;
}

bool parseMatrixText(const QString &text, int taskCount, std::vector<std::vector<int>> *matrix, QString *error)
{
    matrix->clear();
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (const QString &raw : lines) {
        const QString line = raw.trimmed();
        if (line.isEmpty())
            continue;
        std::vector<int> row;
        if (!parseIntList(line, taskCount, QStringLiteral("矩阵第 %1 行").arg(matrix->size() + 1), &row, error))
            return false;
        matrix->push_back(std::move(row));
    }

    if (static_cast<int>(matrix->size()) != taskCount) {
        *error = QStringLiteral("依赖/通信矩阵应有 %1 行，当前为 %2 行").arg(taskCount).arg(matrix->size());
        return false;
    }
    return true;
}

} // namespace

TaskInputPanel::TaskInputPanel(QWidget *parent)
    : QWidget(parent)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(12);

    form_ = new QFormLayout;
    form_->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    form_->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form_->setHorizontalSpacing(14);
    form_->setVerticalSpacing(12);
    root->addLayout(form_);

    auto makeSpin = [this](int minimum, int maximum, int value) {
        auto *spin = new QSpinBox(this);
        spin->setRange(minimum, maximum);
        spin->setValue(value);
        spin->setMinimumWidth(120);
        return spin;
    };

    coreCount_ = makeSpin(1, 128, 2);
    fpgaCount_ = makeSpin(0, 128, 1);
    taskCount_ = makeSpin(1, 4096, 8);
    modulesNum_ = makeSpin(1, 256, 3);
    maxTasks_ = makeSpin(1, 4096, 4);
    areaConstraint_ = makeSpin(0, 1000000, 0);

    auto makeLine = [this](const QString &placeholder) {
        auto *line = new QLineEdit(this);
        line->setPlaceholderText(placeholder);
        line->setClearButtonEnabled(true);
        return line;
    };

    softExec_ = makeLine(QStringLiteral("例如：4, 5, 4, 5, 3"));
    hardExec_ = makeLine(QStringLiteral("例如：2, 3, 1, 2, 1"));
    hardwareArea_ = makeLine(QStringLiteral("例如：4, 2, 4, 7, 5"));
    releaseTime_ = makeLine(QStringLiteral("例如：0, 0, 0, 1, 2"));

    linkBox_ = new QComboBox(this);
    linkBox_->addItem(QStringLiteral("单链接"), static_cast<int>(embedded::PartitionLink::Single));
    linkBox_->addItem(QStringLiteral("全链接"), static_cast<int>(embedded::PartitionLink::Full));
    linkBox_->addItem(QStringLiteral("均链接"), static_cast<int>(embedded::PartitionLink::Average));
    linkBox_->setMinimumWidth(160);

    matrix_ = new QPlainTextEdit(this);
    matrix_->setPlaceholderText(QStringLiteral("每行一个任务，元素使用逗号或空格分隔\n0,0,1\n0,0,0\n1,0,0"));
    matrix_->setMinimumHeight(170);
    matrix_->setTabChangesFocus(true);
    QFont mono = matrix_->font();
    mono.setFamily(QStringLiteral("Menlo"));
    matrix_->setFont(mono);

    form_->addRow(QStringLiteral("调度核心数"), coreCount_);
    form_->addRow(QStringLiteral("FPGA 通道数"), fpgaCount_);
    form_->addRow(QStringLiteral("任务数量"), taskCount_);
    form_->addRow(QStringLiteral("模块数量"), modulesNum_);
    form_->addRow(QStringLiteral("模块最大任务数"), maxTasks_);
    form_->addRow(QStringLiteral("任务软执行时间"), softExec_);
    form_->addRow(QStringLiteral("任务硬执行时间"), hardExec_);
    form_->addRow(QStringLiteral("任务面积"), hardwareArea_);
    form_->addRow(QStringLiteral("面积约束"), areaConstraint_);
    form_->addRow(QStringLiteral("任务释放时间"), releaseTime_);
    form_->addRow(QStringLiteral("划分方式"), linkBox_);
    form_->addRow(QStringLiteral("依赖 / 通信矩阵"), matrix_);

    hint_ = new QLabel(this);
    hint_->setObjectName("mutedLabel");
    hint_->setWordWrap(true);
    root->addWidget(hint_);

    setMode(mode_);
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

    setFieldVisible(coreCount_, multiProcessor || hardwareSoftware);
    setFieldVisible(fpgaCount_, hardwareSoftware);
    setFieldVisible(taskCount_, true);
    setFieldVisible(modulesNum_, modulePartition);
    setFieldVisible(maxTasks_, modulePartition);
    setFieldVisible(softExec_, taskPriority || multiProcessor || hardwareSoftware);
    setFieldVisible(hardExec_, hardwareSoftware);
    setFieldVisible(hardwareArea_, hardwareSoftware);
    setFieldVisible(areaConstraint_, hardwareSoftware);
    setFieldVisible(releaseTime_, taskPriority || multiProcessor || hardwareSoftware);
    setFieldVisible(linkBox_, modulePartition);
    setFieldVisible(matrix_, graphPartition || modulePartition || taskPriority || multiProcessor || hardwareSoftware);

    if (taskPriority) {
        hint_->setText(QStringLiteral("任务执行时间、释放时间按任务顺序填写；矩阵为 N×N 依赖关系，0 表示无依赖。"));
    } else if (multiProcessor) {
        hint_->setText(QStringLiteral("填写处理器数量与任务执行时间；调度器会按依赖关系把任务分配到各核心。"));
    } else if (modulePartition) {
        hint_->setText(QStringLiteral("通信矩阵为 N×N 对称矩阵；模块数量/最大任务数用于约束划分结果。"));
    } else if (graphPartition) {
        hint_->setText(QStringLiteral("只需填写任务数和 N×N 通信矩阵，KL 算法会把任务划分为两个集合。"));
    } else {
        hint_->setText(QStringLiteral("软/硬执行时间、硬件面积与面积约束用于决定任务放在 CPU 还是 FPGA；矩阵为通信开销。"));
    }
}

void TaskInputPanel::setFieldVisible(QWidget *field, bool visible)
{
    form_->setRowVisible(field, visible);
}

void TaskInputPanel::setValues(const embedded::TaskSet &taskSet)
{
    if (taskSet.coreCount > 0)
        coreCount_->setValue(taskSet.coreCount);
    fpgaCount_->setValue(taskSet.fpgaCount);
    taskCount_->setValue(taskSet.taskCount);
    if (taskSet.modulesNum > 0)
        modulesNum_->setValue(taskSet.modulesNum);
    if (taskSet.maxTasksPerModule > 0)
        maxTasks_->setValue(taskSet.maxTasksPerModule);
    areaConstraint_->setValue(taskSet.areaConstraint);

    softExec_->setText(joinInts(taskSet.softExecTime));
    hardExec_->setText(joinInts(taskSet.hardExecTime));
    hardwareArea_->setText(joinInts(taskSet.hardwareArea));
    releaseTime_->setText(joinInts(taskSet.releaseTime));
    for (QLineEdit *line : {softExec_, hardExec_, hardwareArea_, releaseTime_})
        line->setCursorPosition(0);
    matrix_->setPlainText(formatMatrix(taskSet.communicationCost));
    matrix_->moveCursor(QTextCursor::Start);
    setLink(taskSet.link);
}

embedded::TaskSet TaskInputPanel::values(QString *error) const
{
    embedded::TaskSet taskSet;
    taskSet.taskCount = taskCount_->value();
    taskSet.coreCount = coreCount_->value();
    taskSet.fpgaCount = fpgaCount_->value();
    taskSet.modulesNum = modulesNum_->value();
    taskSet.maxTasksPerModule = maxTasks_->value();
    taskSet.areaConstraint = areaConstraint_->value();
    taskSet.link = link();

    const int n = taskSet.taskCount;

    if (mode_ == embedded::InputMode::TaskPriority || mode_ == embedded::InputMode::MultiProcessor
        || mode_ == embedded::InputMode::HardwareSoftware) {
        if (!parseIntList(softExec_->text(), n, QStringLiteral("任务软执行时间"), &taskSet.softExecTime, error))
            return {};
    }

    if (mode_ == embedded::InputMode::HardwareSoftware) {
        if (!parseIntList(hardExec_->text(), n, QStringLiteral("任务硬执行时间"), &taskSet.hardExecTime, error))
            return {};
        if (!parseIntList(hardwareArea_->text(), n, QStringLiteral("任务面积"), &taskSet.hardwareArea, error))
            return {};
    }

    if (mode_ == embedded::InputMode::TaskPriority || mode_ == embedded::InputMode::MultiProcessor
        || mode_ == embedded::InputMode::HardwareSoftware) {
        if (!parseIntList(releaseTime_->text(), n, QStringLiteral("任务释放时间"), &taskSet.releaseTime, error, true))
            return {};
    }

    if (!parseMatrixText(matrix_->toPlainText(), n, &taskSet.communicationCost, error))
        return {};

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
    softExec_->clear();
    hardExec_->clear();
    hardwareArea_->clear();
    releaseTime_->clear();
    matrix_->clear();
    areaConstraint_->setValue(0);
}

embedded::PartitionLink TaskInputPanel::link() const
{
    return static_cast<embedded::PartitionLink>(linkBox_->currentData().toInt());
}

void TaskInputPanel::setLink(embedded::PartitionLink link)
{
    const int index = linkBox_->findData(static_cast<int>(link));
    if (index >= 0)
        linkBox_->setCurrentIndex(index);
}
