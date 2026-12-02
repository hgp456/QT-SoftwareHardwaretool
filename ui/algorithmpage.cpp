#include "algorithmpage.h"

#include "algorithm_runner.h"
#include "resultdata.h"
#include "resultview.h"
#include "taskinputpanel.h"
#include "theme.h"

#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QProgressDialog>
#include <QResizeEvent>
#include <QShowEvent>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QSplitter>
#include <QTabWidget>
#include <QTimer>
#include <QStyle>
#include <QVBoxLayout>

namespace {

QPushButton *makeButton(const QString &text, QWidget *parent = nullptr)
{
    auto *button = new QPushButton(text, parent);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

} // namespace

AlgorithmPage::AlgorithmPage(const AlgorithmSpec &spec, QWidget *parent)
    : QWidget(parent)
    , spec_(spec)
{
    buildUi();
}

void AlgorithmPage::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 20);
    root->setSpacing(14);

    auto *eyebrowRow = new QHBoxLayout;
    eyebrowRow->setContentsMargins(0, 0, 0, 0);
    eyebrowRow->setSpacing(8);
    eyebrowRow->addWidget(makePinStrip(6, this));
    auto *eyebrow = new QLabel(QStringLiteral("ALGORITHM · %1").arg(spec_.tag), this);
    eyebrow->setObjectName(QStringLiteral("pageEyebrow"));
    eyebrowRow->addWidget(eyebrow);
    eyebrowRow->addStretch();
    root->addLayout(eyebrowRow);

    auto *titleRow = new QHBoxLayout;
    titleRow->setContentsMargins(0, 0, 0, 0);
    auto *title = new QLabel(spec_.title, this);
    title->setObjectName("pageTitle");
    titleRow->addWidget(title);
    titleRow->addStretch();
    auto *modeChip = new QLabel(spec_.tag, this);
    modeChip->setObjectName(QStringLiteral("chip"));
    modeChip->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    titleRow->addWidget(modeChip, 0, Qt::AlignVCenter);
    root->addLayout(titleRow);

    auto *description = new QLabel(spec_.description, this);
    description->setObjectName("pageDescription");
    description->setWordWrap(true);
    root->addWidget(description);

    if (spec_.placeholder) {
        auto *placeholder = new QFrame(this);
        placeholder->setProperty("card", true);
        auto *layout = new QVBoxLayout(placeholder);
        layout->setContentsMargins(28, 28, 28, 28);
        auto *label = new QLabel(QStringLiteral("该功能在原版本中没有实现逻辑，当前保留为占位页面。\n"
                                                "核心算法接口已经拆分到纯 C++ core 中，后续可以独立实现并接入。"),
                                 placeholder);
        label->setWordWrap(true);
        label->setAlignment(Qt::AlignCenter);
        label->setObjectName("placeholderLabel");
        layout->addWidget(label);
        root->addWidget(placeholder, 1);
        return;
    }

    splitter_ = new QSplitter(Qt::Horizontal, this);
    splitter_->setChildrenCollapsible(false);
    root->addWidget(splitter_, 1);

    inputCard_ = new QFrame(splitter_);
    inputCard_->setProperty("card", true);
    inputCard_->setFixedWidth(480);
    applySoftShadow(inputCard_, 36, 10, QColor(15, 23, 42, 24));
    auto *inputLayout = new QVBoxLayout(inputCard_);
    inputLayout->setContentsMargins(16, 16, 16, 16);
    inputLayout->setSpacing(12);

    auto *importButton = makeButton(QStringLiteral("从文件导入"), inputCard_);
    auto *sampleButton = makeButton(QStringLiteral("载入示例"), inputCard_);
    auto *clearButton = makeButton(QStringLiteral("清空"), inputCard_);

    auto *topButtons = new QHBoxLayout;
    topButtons->setContentsMargins(0, 0, 0, 0);
    topButtons->addWidget(importButton);
    topButtons->addWidget(sampleButton);
    topButtons->addStretch();
    topButtons->addWidget(clearButton);
    inputLayout->addLayout(topButtons);

    input_ = new TaskInputPanel(inputCard_);
    input_->setAutoFillBackground(false);
    inputLayout->addWidget(input_, 1);

    batchButton_ = makeButton(QStringLiteral("批量运行"), inputCard_);
    batchButton_->setVisible(spec_.supportsBatch);
    runButton_ = makeButton(QStringLiteral("运行"), inputCard_);
    runButton_->setProperty("role", "primary");
    runButton_->setDefault(true);

    auto *runButtons = new QHBoxLayout;
    runButtons->setContentsMargins(0, 0, 0, 0);
    runButtons->addWidget(batchButton_);
    runButtons->addStretch();
    runButtons->addWidget(runButton_);
    inputLayout->addLayout(runButtons);

    status_ = new QLabel(inputCard_);
    status_->setObjectName("mutedLabel");
    status_->setWordWrap(true);
    inputLayout->addWidget(status_);

    splitter_->addWidget(inputCard_);

    result_ = new ResultView(splitter_);
    splitter_->addWidget(result_);
    splitter_->setStretchFactor(0, 0);
    splitter_->setStretchFactor(1, 1);
    splitter_->setSizes({400, 860});

    narrowTabs_ = new QTabWidget(this);
    narrowTabs_->setObjectName(QStringLiteral("narrowTabs"));
    narrowTabs_->setDocumentMode(true);
    narrowTabs_->hide();
    root->addWidget(narrowTabs_, 1);

    input_->setMode(spec_.mode);
    setStatus(QStringLiteral("准备就绪"));

    connect(importButton, &QPushButton::clicked, this, &AlgorithmPage::importFile);
    connect(sampleButton, &QPushButton::clicked, this, &AlgorithmPage::loadSample);
    connect(clearButton, &QPushButton::clicked, this, &AlgorithmPage::clearAll);
    connect(runButton_, &QPushButton::clicked, this, &AlgorithmPage::runAlgorithm);
    connect(batchButton_, &QPushButton::clicked, this, &AlgorithmPage::runBatch);
}

void AlgorithmPage::applyResponsiveLayout(bool narrow)
{
    if (narrow == narrowMode_ || !splitter_ || !narrowTabs_)
        return;

    narrowMode_ = narrow;
    if (result_)
        result_->setCompact(narrow);
    if (narrow) {
        splitter_->hide();
        inputCard_->setMinimumWidth(0);
        inputCard_->setMaximumWidth(QWIDGETSIZE_MAX);
        inputCard_->setMaximumHeight(QWIDGETSIZE_MAX);
        inputCard_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        narrowTabs_->addTab(inputCard_, QStringLiteral("任务输入"));
        narrowTabs_->addTab(result_, QStringLiteral("运行结果"));
        narrowTabs_->setCurrentIndex(0);
        narrowTabs_->show();
        layout()->activate();
    } else {
        while (narrowTabs_->count() > 0)
            narrowTabs_->removeTab(0);
        narrowTabs_->hide();
        inputCard_->setFixedWidth(480);
        inputCard_->setMaximumHeight(QWIDGETSIZE_MAX);
        inputCard_->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
        splitter_->insertWidget(0, inputCard_);
        splitter_->insertWidget(1, result_);
        splitter_->setSizes({500, 800});
        splitter_->show();
        layout()->activate();
        splitter_->updateGeometry();
    }
}

void AlgorithmPage::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (isVisible())
        applyResponsiveLayout(width() < 1000);
}

void AlgorithmPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    QTimer::singleShot(0, this, [this] { applyResponsiveLayout(width() < 1000); });
}

void AlgorithmPage::setStatus(const QString &text, bool error)
{
    status_->setText(text);
    status_->setProperty("error", error);
    status_->style()->unpolish(status_);
    status_->style()->polish(status_);
}

void AlgorithmPage::importFile()
{
    QSettings settings;
    const QString start = settings.value(QStringLiteral("paths/lastInput"),
                                         QDir::homePath()).toString();
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("打开任务文件"), start,
                                                      QStringLiteral("任务文件 (*.txt);;所有文件 (*)"));
    if (path.isEmpty())
        return;

    QString error;
    if (!input_->loadFile(path, &error)) {
        QMessageBox::warning(this, QStringLiteral("导入失败"), error);
        setStatus(QStringLiteral("导入失败"), true);
        return;
    }

    settings.setValue(QStringLiteral("paths/lastInput"), QFileInfo(path).absolutePath());
    setStatus(QStringLiteral("已载入 %1").arg(QFileInfo(path).fileName()));
}

void AlgorithmPage::loadSample()
{
    if (spec_.sampleResource.isEmpty())
        return;

    QFile file(spec_.sampleResource);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, QStringLiteral("载入示例失败"), file.errorString());
        return;
    }

    const embedded::ParseResult parsed = embedded::parseTaskSetText(file.readAll().toStdString(), spec_.mode);
    if (!parsed.ok) {
        QMessageBox::warning(this, QStringLiteral("载入示例失败"), QString::fromStdString(parsed.error));
        return;
    }

    input_->setValues(parsed.data);
    setStatus(QStringLiteral("已载入内置示例，可直接点击“运行”"));
}

void AlgorithmPage::clearAll()
{
    input_->clear();
    result_->clear();
    setStatus(QStringLiteral("已清空"));
}

void AlgorithmPage::runAlgorithm()
{
    if (spec_.placeholder)
        return;

    QString inputError;
    const embedded::TaskSet taskSet = input_->values(&inputError);
    if (!inputError.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("输入有误"), inputError);
        setStatus(inputError, true);
        return;
    }

    runButton_->setEnabled(false);
    batchButton_->setEnabled(false);
    QApplication::setOverrideCursor(Qt::WaitCursor);
    setStatus(QStringLiteral("正在运行…"));

    QElapsedTimer timer;
    timer.start();
    std::string error;
    const embedded::CoreResult coreResult = embedded::runCoreAlgorithm(spec_.id.toStdString(), taskSet, &error);
    const qint64 elapsedMs = timer.elapsed();

    QApplication::restoreOverrideCursor();
    runButton_->setEnabled(true);
    batchButton_->setEnabled(true);

    if (!error.empty()) {
        QMessageBox::critical(this, QStringLiteral("运行失败"), QString::fromStdString(error));
        setStatus(QString::fromStdString(error), true);
        return;
    }

    ResultData data = toResultData(coreResult);
    if (data.title.isEmpty())
        data.title = spec_.title;
    result_->setResult(data);
    if (narrowMode_ && narrowTabs_)
        narrowTabs_->setCurrentWidget(result_);
    setStatus(QStringLiteral("完成，用时 %1 ms").arg(elapsedMs));
}

void AlgorithmPage::runBatch()
{
    if (!spec_.supportsBatch)
        return;

    QSettings settings;
    const QString start = settings.value(QStringLiteral("paths/lastBatch"),
                                         QDir::homePath()).toString();
    const QString folder = QFileDialog::getExistingDirectory(this, QStringLiteral("选择任务集文件夹"), start);
    if (folder.isEmpty())
        return;

    settings.setValue(QStringLiteral("paths/lastBatch"), folder);
    runBatchFor(folder);
}

void AlgorithmPage::runBatchFor(const QString &folder)
{
    const QDir directory(folder);
    const QStringList files = directory.entryList({QStringLiteral("*.txt")}, QDir::Files, QDir::Name);
    if (files.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("批量运行"), QStringLiteral("该文件夹中没有 .txt 任务文件。"));
        return;
    }

    constexpr int repeats = 11;
    QProgressDialog progress(QStringLiteral("正在批量运行…"), QStringLiteral("取消"), 0, files.size() * repeats, this);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    progress.setValue(0);

    int runs = 0;
    long long totalEndTime = 0;
    long long totalNanoseconds = 0;
    int failures = 0;

    runButton_->setEnabled(false);
    batchButton_->setEnabled(false);
    QApplication::setOverrideCursor(Qt::WaitCursor);

    for (int repeat = 0; repeat < repeats; ++repeat) {
        for (const QString &fileName : files) {
            if (progress.wasCanceled())
                break;

            const QString path = directory.filePath(fileName);
            QFile input(path);
            if (!input.open(QIODevice::ReadOnly | QIODevice::Text)) {
                ++failures;
                progress.setValue(progress.value() + 1);
                continue;
            }
            const embedded::ParseResult parsed = embedded::parseTaskSetText(input.readAll().toStdString(),
                                                                             embedded::InputMode::HardwareSoftware);
            if (!parsed.ok) {
                ++failures;
            } else {
                QElapsedTimer timer;
                timer.start();
                std::string error;
                const embedded::CoreResult result = embedded::runCoreAlgorithm(spec_.id.toStdString(),
                                                                               parsed.data, &error);
                const qint64 nanoseconds = timer.nsecsElapsed();
                if (error.empty()) {
                    ++runs;
                    totalEndTime += result.endTime;
                    totalNanoseconds += nanoseconds;
                } else {
                    ++failures;
                }
            }

            progress.setValue(progress.value() + 1);
            QApplication::processEvents();
        }
        if (progress.wasCanceled())
            break;
    }

    progress.close();
    QApplication::restoreOverrideCursor();
    runButton_->setEnabled(true);
    batchButton_->setEnabled(true);

    if (runs == 0) {
        setStatus(QStringLiteral("批量运行失败"), true);
        QMessageBox::warning(this, QStringLiteral("批量运行"),
                             QStringLiteral("没有成功运行任何任务文件（失败 %1 个）。").arg(failures));
        return;
    }

    const double averageSchedule = static_cast<double>(totalEndTime) / runs;
    const double averageMicroseconds = static_cast<double>(totalNanoseconds) / runs / 1000.0;
    const QString summary = QStringLiteral("任务文件：%1 个\n重复次数：%2\n成功运行：%3 次\n失败：%4 次\n"
                                           "平均调度长度：%5\n平均耗时：%6 µs")
                                .arg(files.size())
                                .arg(repeats)
                                .arg(runs)
                                .arg(failures)
                                .arg(averageSchedule, 0, 'f', 2)
                                .arg(averageMicroseconds, 0, 'f', 1);

    setStatus(QStringLiteral("批量运行完成：%1 次，平均调度长度 %2")
                  .arg(runs)
                  .arg(averageSchedule, 0, 'f', 2));
    QMessageBox::information(this, QStringLiteral("批量运行结果"), summary);
}
