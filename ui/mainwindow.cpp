#include "mainwindow.h"

#include "algorithmpage.h"
#include "circuitbackdrop.h"
#include "helpdialog.h"
#include "theme.h"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QFrame>
#include <QGridLayout>
#include <QGuiApplication>
#include <QResizeEvent>
#include <QScreen>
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
#include <QTimer>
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
    setMinimumSize(900, 600);

    const QRect available = QGuiApplication::primaryScreen()->availableGeometry();
    const QSize target(qMin(1360, static_cast<int>(available.width() * 0.92)),
                      qMin(860, static_cast<int>(available.height() * 0.90)));
    resize(target);
    move(available.center() - rect().center());

    buildUi();
    buildMenu();

    QSettings settings;
    const QByteArray geometry = settings.value(QStringLiteral("window/geometry")).toByteArray();
    if (!geometry.isEmpty())
        restoreGeometry(geometry);

    if (width() > available.width() || height() > available.height())
        resize(qMin(width(), available.width()), qMin(height(), available.height()));
    if (available.width() < 1280 || available.height() < 760)
        setWindowState(windowState() | Qt::WindowMaximized);

    statusBar()->showMessage(QStringLiteral("就绪"));
    nav_->setCurrentRow(0);
    relayoutStartCards();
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
    sidebar->setFixedWidth(232);

    auto *layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(18, 24, 18, 18);
    layout->setSpacing(14);

    auto *brandRow = new QHBoxLayout;
    brandRow->setSpacing(12);
    auto *badge = new QLabel(QStringLiteral("E"), sidebar);
    badge->setObjectName(QStringLiteral("brandBadge"));
    badge->setFixedSize(40, 40);
    badge->setAlignment(Qt::AlignCenter);
    brandRow->addWidget(badge);

    auto *brandBox = new QVBoxLayout;
    brandBox->setSpacing(1);
    auto *brand = new QLabel(QStringLiteral("智能嵌入式\n系统课程工具"), sidebar);
    brand->setObjectName(QStringLiteral("brand"));
    brandBox->addWidget(brand);
    auto *subtitle = new QLabel(QStringLiteral("C++ core · Qt UI"), sidebar);
    subtitle->setObjectName(QStringLiteral("sidebarMuted"));
    brandBox->addWidget(subtitle);
    brandRow->addLayout(brandBox, 1);
    layout->addLayout(brandRow);

    auto *section = new QLabel(QStringLiteral("工作台"), sidebar);
    section->setObjectName(QStringLiteral("sidebarSection"));
    layout->addWidget(section);

    nav_ = new QListWidget(sidebar);
    nav_->setObjectName(QStringLiteral("navList"));
    nav_->setFrameShape(QFrame::NoFrame);
    nav_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    nav_->setFocusPolicy(Qt::NoFocus);
    nav_->setSpacing(2);

    nav_->addItem(QStringLiteral("首页"));
    for (const AlgorithmSpec &spec : algorithmSpecs())
        nav_->addItem(spec.title);

    layout->addWidget(nav_, 1);

    auto *help = new QPushButton(QStringLiteral("使用手册"), sidebar);
    help->setObjectName(QStringLiteral("sidebarAction"));
    help->setCursor(Qt::PointingHandCursor);
    layout->addWidget(help);

    auto *version = new QLabel(QStringLiteral("v0.2 · 跨平台重构"), sidebar);
    version->setObjectName(QStringLiteral("sidebarMuted"));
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

    auto *hero = new CircuitBackdrop(content);
    hero->setObjectName(QStringLiteral("heroCard"));
    auto *heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(34, 30, 34, 30);
    heroLayout->setSpacing(24);

    auto *heroText = new QVBoxLayout;
    heroText->setSpacing(8);
    auto *eyebrow = new QLabel(QStringLiteral("智能嵌入式系统设计 · 算法演示"), hero);
    eyebrow->setObjectName(QStringLiteral("heroEyebrow"));
    heroText->addWidget(eyebrow);

    auto *title = new QLabel(QStringLiteral("从任务图到软硬件划分"), hero);
    title->setObjectName(QStringLiteral("heroTitle"));
    heroText->addWidget(title);

    auto *intro = new QLabel(QStringLiteral(
                                 "把《智能嵌入式系统设计》中的任务优先级、划分与调度算法做成可操作的演示："
                                 "输入任务参数，查看调度顺序、任务关系图和甘特图。"),
                             hero);
    intro->setObjectName(QStringLiteral("heroSubtitle"));
    intro->setWordWrap(true);
    heroText->addWidget(intro);
    heroLayout->addLayout(heroText, 1);

    auto *heroTags = new QVBoxLayout;
    heroTags->setSpacing(8);
    heroTags->setAlignment(Qt::AlignRight | Qt::AlignTop);
    for (const QString &text : {QStringLiteral("C++17 CORE"),
                                QStringLiteral("QT 6 UI"),
                                QStringLiteral("EMBEDDED READY")}) {
        auto *tag = new QLabel(text, hero);
        tag->setObjectName(QStringLiteral("heroChip"));
        tag->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
        heroTags->addWidget(tag, 0, Qt::AlignRight);
    }
    heroLayout->addLayout(heroTags);

    applySoftShadow(hero, 40, 14, QColor(30, 42, 74, 64));
    layout->addWidget(hero);

    cardsGrid_ = new QGridLayout;
    cardsGrid_->setHorizontalSpacing(16);
    cardsGrid_->setVerticalSpacing(16);
    layout->addLayout(cardsGrid_);

    int index = 0;
    for (const AlgorithmSpec &spec : algorithmSpecs()) {
        auto *card = new QFrame(content);
        card->setProperty("card", true);
        card->setMinimumHeight(176);
        auto *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(18, 18, 18, 18);
        cardLayout->setSpacing(8);

        auto *cardTop = new QHBoxLayout;
        auto *indexLabel = new QLabel(QStringLiteral("%1").arg(index + 1, 2, 10, QLatin1Char('0')), card);
        indexLabel->setObjectName(QStringLiteral("indexLabel"));
        cardTop->addWidget(indexLabel);
        cardTop->addStretch();
        auto *tag = new QLabel(spec.tag, card);
        tag->setObjectName(QStringLiteral("chip"));
        tag->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
        cardTop->addWidget(tag);
        cardLayout->addLayout(cardTop);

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

        applySoftShadow(card, 22, 6, QColor(15, 23, 42, 20));
        cards_.append(card);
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
    applySoftShadow(helpCard, 22, 6, QColor(15, 23, 42, 20));
    layout->addWidget(helpCard);

    layout->addStretch();
    scroll->setWidget(content);
    relayoutStartCards();
    return scroll;
}

void MainWindow::relayoutStartCards()
{
    if (!cardsGrid_ || cards_.isEmpty())
        return;

    while (QLayoutItem *item = cardsGrid_->takeAt(0))
        delete item;

    const int availableWidth = stack_ ? stack_->width() : width();
    const int columns = availableWidth >= 1500 ? 3 : (availableWidth >= 760 ? 2 : 1);
    for (int i = 0; i < cards_.size(); ++i)
        cardsGrid_->addWidget(cards_.at(i), i / columns, i % columns);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    if (sidebar_) {
        const int targetWidth = width() < 1200 ? 196 : 232;
        if (sidebar_->width() != targetWidth)
            sidebar_->setFixedWidth(targetWidth);
    }
    QTimer::singleShot(0, this, [this] { relayoutStartCards(); });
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
