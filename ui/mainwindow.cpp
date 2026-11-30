#include "mainwindow.h"

#include "algorithmpage.h"
#include "helpdialog.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>

namespace {

QVector<AlgorithmSpec> algorithmSpecs()
{
    return {
        {QStringLiteral("taspa"), QStringLiteral("TaPSA"),
         QStringLiteral("按任务优先级对 DAG 任务进行静态优先级分配，输出任务执行顺序与优先级值。"),
         QStringLiteral(":/samples/taspa.txt"), QStringLiteral("任务优先级"),
         embedded::InputMode::TaskPriority, false, false},
        {QStringLiteral("muppa"), QStringLiteral("MuPPA"),
         QStringLiteral("面向多处理器平台的任务划分与调度，按依赖关系把任务分配到各核心并统计核心占用。"),
         QStringLiteral(":/samples/muppa.txt"), QStringLiteral("多处理器"),
         embedded::InputMode::MultiProcessor, false, false},
        {QStringLiteral("mmm"), QStringLiteral("MMM"),
         QStringLiteral("多模块划分：支持单链接、全链接、均链接三种聚类方式，并限制模块数量与模块规模。"),
         QStringLiteral(":/samples/mmm.txt"), QStringLiteral("聚类划分"),
         embedded::InputMode::ModulePartition, false, false},
        {QStringLiteral("kl"), QStringLiteral("KL"),
         QStringLiteral("Kernighan–Lin 图划分算法，把通信图划分为两个集合，并给出通信代价变化。"),
         QStringLiteral(":/samples/kl.txt"), QStringLiteral("图划分"),
         embedded::InputMode::GraphPartition, false, false},
        {QStringLiteral("hspa"), QStringLiteral("HSPA"),
         QStringLiteral("基于硬件实现增益的软硬件划分：在面积约束下选择任务放到 CPU 或 FPGA，并生成调度甘特图。"),
         QStringLiteral(":/samples/hspa.txt"), QStringLiteral("软硬件协同"),
         embedded::InputMode::HardwareSoftware, true, false},
        {QStringLiteral("hspa-cp"), QStringLiteral("HSPA 关键路径"),
         QStringLiteral("基于关键路径的软硬件划分变体，优先处理关键路径上的任务，并支持批量任务集评估。"),
         QStringLiteral(":/samples/hspa.txt"), QStringLiteral("关键路径"),
         embedded::InputMode::HardwareSoftware, true, false},
        {QStringLiteral("hspa-ga"), QStringLiteral("HSPA 遗传算法"),
         QStringLiteral("用遗传算法搜索软硬件划分方案，以调度长度和硬件面积为适应度进行迭代。"),
         QStringLiteral(":/samples/hspa.txt"), QStringLiteral("遗传算法"),
         embedded::InputMode::HardwareSoftware, false, false},
        {QStringLiteral("eshc"), QStringLiteral("ESHC"),
         QStringLiteral("原版本的 ESHC 页面未实现运行逻辑；这里保留占位说明，核心接口可按同一方式接入。"),
         QString(), QStringLiteral("调度"),
         embedded::InputMode::HardwareSoftware, false, true},
        {QStringLiteral("traffic"), QStringLiteral("交通标志识别"),
         QStringLiteral("原版本保留的占位页面；核心算法接口已拆分，可独立实现后接入。"),
         QString(), QStringLiteral("规划中"),
         embedded::InputMode::HardwareSoftware, false, true},
    };
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("智能嵌入式系统课程工具"));
    setWindowIcon(QIcon(QStringLiteral(":/images/logo.ico")));
    setMinimumSize(1080, 720);
    resize(1360, 860);

    buildUi();
    buildMenu();

    QSettings settings;
    const QByteArray geometry = settings.value(QStringLiteral("window/geometry")).toByteArray();
    if (!geometry.isEmpty())
        restoreGeometry(geometry);

    statusBar()->showMessage(QStringLiteral("就绪"));
    nav_->setCurrentRow(0);
}

MainWindow::~MainWindow() = default;

void MainWindow::buildUi()
{
    auto *central = new QWidget(this);
    auto *layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    sidebar_ = buildSidebar();
    layout->addWidget(sidebar_);

    stack_ = new QStackedWidget(central);
    stack_->addWidget(buildStartPage());
    pageIndex_.insert(QStringLiteral("home"), 0);

    for (const AlgorithmSpec &spec : algorithmSpecs()) {
        auto *page = new AlgorithmPage(spec, stack_);
        pageIndex_.insert(spec.id, stack_->addWidget(page));
    }

    layout->addWidget(stack_, 1);
    setCentralWidget(central);

    connect(nav_, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row < 0 || row >= stack_->count())
            return;
        stack_->setCurrentIndex(row);
        if (row > 0) {
            const QString title = nav_->item(row)->text();
            statusBar()->showMessage(QStringLiteral("当前：%1").arg(title));
        } else {
            statusBar()->showMessage(QStringLiteral("就绪"));
        }
    });
}

QWidget *MainWindow::buildSidebar()
{
    auto *sidebar = new QFrame(this);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(226);

    auto *layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(16, 22, 16, 16);
    layout->setSpacing(14);

    auto *brand = new QLabel(QStringLiteral("智能嵌入式\n系统课程工具"), sidebar);
    brand->setObjectName(QStringLiteral("brand"));
    brand->setWordWrap(true);
    layout->addWidget(brand);

    auto *subtitle = new QLabel(QStringLiteral("C++ core · Qt UI"), sidebar);
    subtitle->setObjectName(QStringLiteral("mutedLabel"));
    layout->addWidget(subtitle);

    nav_ = new QListWidget(sidebar);
    nav_->setObjectName(QStringLiteral("navList"));
    nav_->setFrameShape(QFrame::NoFrame);
    nav_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    nav_->setFocusPolicy(Qt::NoFocus);

    nav_->addItem(QStringLiteral("首页"));
    for (const AlgorithmSpec &spec : algorithmSpecs())
        nav_->addItem(spec.title);

    layout->addWidget(nav_, 1);

    auto *help = new QPushButton(QStringLiteral("使用手册"), sidebar);
    help->setCursor(Qt::PointingHandCursor);
    layout->addWidget(help);

    auto *version = new QLabel(QStringLiteral("v0.2 · 跨平台重构"), sidebar);
    version->setObjectName(QStringLiteral("mutedLabel"));
    layout->addWidget(version);

    connect(help, &QPushButton::clicked, this, &MainWindow::showHelp);
    return sidebar;
}

QWidget *MainWindow::buildStartPage()
{
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto *content = new QWidget(scroll);
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(40, 34, 40, 34);
    layout->setSpacing(18);

    auto *eyebrow = new QLabel(QStringLiteral("智能嵌入式系统设计 · 算法演示"), content);
    eyebrow->setObjectName(QStringLiteral("eyebrow"));
    layout->addWidget(eyebrow);

    auto *title = new QLabel(QStringLiteral("从任务图到软硬件划分"), content);
    title->setObjectName(QStringLiteral("heroTitle"));
    layout->addWidget(title);

    auto *intro = new QLabel(QStringLiteral(
                                 "工具实现了《智能嵌入式系统设计》中的任务优先级、划分与调度算法。"
                                 "输入任务参数即可查看调度顺序、任务关系图和甘特图；"
                                 "算法核心已拆分为无 Qt 依赖的纯 C++，可交叉编译到嵌入式平台。"),
                             content);
    intro->setObjectName(QStringLiteral("heroSubtitle"));
    intro->setWordWrap(true);
    intro->setMaximumWidth(820);
    layout->addWidget(intro);

    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(16);
    layout->addLayout(grid);

    int index = 0;
    for (const AlgorithmSpec &spec : algorithmSpecs()) {
        auto *card = new QFrame(content);
        card->setProperty("card", true);
        card->setMinimumHeight(176);
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(18, 18, 18, 18);
        cardLayout->setSpacing(8);

        auto *tag = new QLabel(spec.tag, card);
        tag->setObjectName(QStringLiteral("chip"));
        tag->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
        cardLayout->addWidget(tag);

        auto *name = new QLabel(spec.title, card);
        name->setObjectName(QStringLiteral("cardTitle"));
        cardLayout->addWidget(name);

        auto *description = new QLabel(spec.description, card);
        description->setObjectName(QStringLiteral("mutedLabel"));
        description->setWordWrap(true);
        cardLayout->addWidget(description, 1);

        auto *open = new QPushButton(spec.placeholder ? QStringLiteral("开发中") : QStringLiteral("打开"), card);
        open->setProperty("role", spec.placeholder ? QString() : QStringLiteral("secondary"));
        open->setCursor(Qt::PointingHandCursor);
        open->setEnabled(!spec.placeholder);
        cardLayout->addWidget(open, 0, Qt::AlignRight);

        const QString id = spec.id;
        connect(open, &QPushButton::clicked, this, [this, id] { showPage(id); });

        grid->addWidget(card, index / 2, index % 2);
        ++index;
    }

    auto *helpCard = new QFrame(content);
    helpCard->setProperty("card", true);
    auto *helpLayout = new QHBoxLayout(helpCard);
    helpLayout->setContentsMargins(18, 16, 18, 16);
    auto *helpText = new QLabel(QStringLiteral("第一次使用？查看内置手册中的算法说明和示例操作步骤。"), helpCard);
    helpText->setObjectName(QStringLiteral("mutedLabel"));
    helpText->setWordWrap(true);
    helpLayout->addWidget(helpText, 1);
    auto *helpButton = new QPushButton(QStringLiteral("打开使用手册"), helpCard);
    helpButton->setProperty("role", QStringLiteral("secondary"));
    helpButton->setCursor(Qt::PointingHandCursor);
    helpLayout->addWidget(helpButton);
    connect(helpButton, &QPushButton::clicked, this, &MainWindow::showHelp);
    layout->addWidget(helpCard);

    layout->addStretch();
    scroll->setWidget(content);
    return scroll;
}

void MainWindow::buildMenu()
{
    auto *fileMenu = menuBar()->addMenu(QStringLiteral("文件"));
    auto *quit = fileMenu->addAction(QStringLiteral("退出"));
    quit->setShortcut(QKeySequence::Quit);
    connect(quit, &QAction::triggered, this, &QWidget::close);

    auto *viewMenu = menuBar()->addMenu(QStringLiteral("视图"));
    auto *toggleSidebar = viewMenu->addAction(QStringLiteral("显示导航栏"));
    toggleSidebar->setCheckable(true);
    toggleSidebar->setChecked(true);
    connect(toggleSidebar, &QAction::toggled, this, [this](bool visible) {
        if (sidebar_)
            sidebar_->setVisible(visible);
    });

    auto *helpMenu = menuBar()->addMenu(QStringLiteral("帮助"));
    auto *manual = helpMenu->addAction(QStringLiteral("使用手册"));
    manual->setShortcut(QKeySequence::HelpContents);
    connect(manual, &QAction::triggered, this, &MainWindow::showHelp);

    auto *about = helpMenu->addAction(QStringLiteral("关于"));
    connect(about, &QAction::triggered, this, &MainWindow::showAbout);

    auto *aboutQt = helpMenu->addAction(QStringLiteral("关于 Qt"));
    connect(aboutQt, &QAction::triggered, qApp, &QApplication::aboutQt);
}

void MainWindow::showPage(const QString &id)
{
    const auto it = pageIndex_.constFind(id);
    if (it == pageIndex_.constEnd())
        return;
    nav_->setCurrentRow(it.value());
}

AlgorithmPage *MainWindow::page(const QString &id) const
{
    const auto it = pageIndex_.constFind(id);
    if (it == pageIndex_.constEnd() || it.value() < 0 || it.value() >= stack_->count())
        return nullptr;
    return qobject_cast<AlgorithmPage *>(stack_->widget(it.value()));
}

void MainWindow::showHelp()
{
    HelpDialog dialog(this);
    dialog.exec();
}

void MainWindow::showAbout()
{
    QMessageBox::about(this, QStringLiteral("关于智能嵌入式系统课程工具"),
                       QStringLiteral("<b>智能嵌入式系统课程工具</b><br>"
                                      "《智能嵌入式系统设计》算法演示与可视化。<br><br>"
                                      "算法核心为纯 C++17，可独立交叉编译到嵌入式平台；"
                                      "桌面端使用 Qt 6。"));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    QSettings settings;
    settings.setValue(QStringLiteral("window/geometry"), saveGeometry());
    QMainWindow::closeEvent(event);
}
