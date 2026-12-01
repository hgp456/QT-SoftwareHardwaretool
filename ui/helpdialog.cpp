#include "helpdialog.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHelpContentWidget>
#include <QHelpEngine>
#include <QHelpIndexWidget>
#include <QHBoxLayout>
#include <QLabel>
#include <QSplitter>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace {

QString helpDirectory()
{
    QStringList candidates;
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (!appData.isEmpty())
        candidates << appData + QStringLiteral("/help");
    candidates << QDir::tempPath() + QStringLiteral("/embedded-design-tool/help");

    for (const QString &candidate : candidates) {
        if (QDir().mkpath(candidate) && QFileInfo(candidate).isWritable())
            return candidate;
    }
    return candidates.last();
}

} // namespace

HelpDialog::HelpDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("使用手册"));
    resize(1060, 720);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(8);

    QString error;
    const QString documentation = ensureDocumentation(&error);

    const QString collectionDirectory = helpDirectory();
    QDir().mkpath(collectionDirectory);
    const QString collectionFile = ensureCollection(&error);

    engine_ = new QHelpEngine(collectionFile, this);
    browser_ = new QTextBrowser(this);
    browser_->setOpenExternalLinks(true);
    browser_->setFrameShape(QFrame::NoFrame);

    if (documentation.isEmpty() || collectionFile.isEmpty()) {
        browser_->setHtml(QStringLiteral("<h2>帮助文档不可用</h2><p>%1</p>").arg(error.toHtmlEscaped()));
        root->addWidget(browser_, 1);
        return;
    }

    if (!engine_->setupData()) {
        qWarning() << "QHelpEngine setupData failed:" << engine_->error();
        browser_->setHtml(QStringLiteral("<h2>帮助文档初始化失败</h2><p>%1</p>")
                              .arg(engine_->error().toHtmlEscaped()));
        root->addWidget(browser_, 1);
        return;
    }

    // The prebuilt collection already registers its namespace. Avoid calling
    // registerDocumentation() here so the same code works across Qt 6.4 and
    // newer Qt versions with different return types.
    const QStringList registered = engine_->registeredDocumentations();
    if (registered.isEmpty()) {
        browser_->setHtml(QStringLiteral("<h2>帮助文档未注册</h2><p>%1</p>")
                              .arg(engine_->error().toHtmlEscaped()));
        root->addWidget(browser_, 1);
        return;
    }

    auto *splitter = new QSplitter(Qt::Horizontal, this);
    auto *tabs = new QTabWidget(splitter);
    tabs->setDocumentMode(true);

    auto *content = engine_->contentWidget();
    auto *index = engine_->indexWidget();
    tabs->addTab(content, QStringLiteral("目录"));
    tabs->addTab(index, QStringLiteral("索引"));
    splitter->addWidget(tabs);
    splitter->addWidget(browser_);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({280, 760});
    root->addWidget(splitter, 1);

    connect(content, &QHelpContentWidget::linkActivated, this,
            [this](const QUrl &link) { browser_->setSource(link); });
    connect(index, &QHelpIndexWidget::linkActivated, this,
            [this](const QUrl &link, const QString &) { browser_->setSource(link); });

    ready_ = true;
    browser_->setHtml(QStringLiteral(
        "<h2>智能嵌入式系统课程工具</h2>"
        "<p>从左侧“目录”选择算法章节，或切换到“索引”搜索关键字。</p>"
        "<p>本手册同时包含 TaPSA、MuPPA、MMM、KL、HSPA 的算法说明和示例操作步骤。</p>"));
}

QString HelpDialog::copyResource(const QString &resource, const QString &fileName, QString *error)
{
    QFile bundled(resource);
    if (!bundled.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QStringLiteral("安装包中缺少帮助资源 %1").arg(resource);
        return {};
    }

    const QString directory = helpDirectory();
    if (!QDir().mkpath(directory)) {
        if (error)
            *error = QStringLiteral("无法创建帮助文档目录：%1").arg(directory);
        return {};
    }

    const QString target = directory + QLatin1Char('/') + fileName;
    const QFileInfo existing(target);
    if (existing.exists() && existing.size() == bundled.size()) {
        QFile::setPermissions(target, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther);
        return target;
    }

    QFile output(target);
    if (!output.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error)
            *error = QStringLiteral("无法写入帮助文档：%1").arg(output.errorString());
        return {};
    }

    output.write(bundled.readAll());
    output.close();
    QFile::setPermissions(target, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther);
    return target;
}

QString HelpDialog::ensureDocumentation(QString *error) const
{
    return copyResource(QStringLiteral(":/help/Tool2.qch"), QStringLiteral("Tool2.qch"), error);
}

QString HelpDialog::ensureCollection(QString *error) const
{
    return copyResource(QStringLiteral(":/help/Tool2.qhc"), QStringLiteral("Tool2.qhc"), error);
}
