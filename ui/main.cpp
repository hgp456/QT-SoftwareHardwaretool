#include "algorithmpage.h"
#include "helpdialog.h"
#include "mainwindow.h"
#include "smoketest.h"

#include <QApplication>
#include <QFile>
#include <QFont>
#include <QMetaObject>
#include <QStyleFactory>
#include <QTabWidget>
#include <QTimer>

int main(int argc, char *argv[])
{
    bool smokeTest = false;
    bool runSample = false;
    bool showGantt = false;
    bool helpSmoke = false;
    bool helpDemo = false;
    bool uiSmoke = false;
    bool windowed = false;
    bool cocoa = false;
    QString screenshotPath;
    QString pageId;
    QSize windowSize;

    for (int i = 1; i < argc; ++i) {
        const QString argument = QString::fromLocal8Bit(argv[i]);
        if (argument == QStringLiteral("--smoke-test")) {
            smokeTest = true;
        } else if (argument == QStringLiteral("--demo")) {
            runSample = true;
        } else if (argument == QStringLiteral("--gantt")) {
            showGantt = true;
        } else if (argument == QStringLiteral("--help-smoke")) {
            helpSmoke = true;
        } else if (argument == QStringLiteral("--help-demo")) {
            helpDemo = true;
        } else if (argument == QStringLiteral("--ui-smoke")) {
            uiSmoke = true;
        } else if (argument == QStringLiteral("--windowed")) {
            windowed = true;
        } else if (argument == QStringLiteral("--cocoa")) {
            cocoa = true;
        } else if (argument == QStringLiteral("--page") && i + 1 < argc) {
            pageId = QString::fromLocal8Bit(argv[++i]);
        } else if (argument == QStringLiteral("--screenshot") && i + 1 < argc) {
            screenshotPath = QString::fromLocal8Bit(argv[++i]);
        } else if (argument == QStringLiteral("--size") && i + 1 < argc) {
            const QStringList parts = QString::fromLocal8Bit(argv[++i]).split(QLatin1Char('x'));
            if (parts.size() == 2)
                windowSize = QSize(parts[0].toInt(), parts[1].toInt());
        }
    }

    if (smokeTest || (!screenshotPath.isEmpty() && !cocoa))
        qputenv("QT_QPA_PLATFORM", "offscreen");

    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
    QApplication app(argc, argv);

    QApplication::setApplicationName(QStringLiteral("智能嵌入式系统课程工具"));
    QApplication::setApplicationDisplayName(QStringLiteral("智能嵌入式系统课程工具"));
    QApplication::setOrganizationName(QStringLiteral("ECNU"));
    QApplication::setApplicationVersion(QStringLiteral("0.2.0"));

    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    QFont font = QApplication::font();
    font.setPointSizeF(font.pointSizeF() + 0.5);
    QApplication::setFont(font);

    QFile style(QStringLiteral(":/qss/app.qss"));
    if (style.open(QIODevice::ReadOnly | QIODevice::Text))
        app.setStyleSheet(QString::fromUtf8(style.readAll()));

    if (smokeTest)
        return runSmokeTest();

    if (helpSmoke) {
        HelpDialog dialog;
        return dialog.isReady() ? 0 : 1;
    }

    if (uiSmoke) {
        MainWindow window;
        window.show();
        QApplication::processEvents();
        return 0;
    }

    if (helpDemo) {
        auto *dialog = new HelpDialog;
        dialog->show();
        QTimer::singleShot(700, &app, [dialog, &app, screenshotPath] {
            if (!screenshotPath.isEmpty())
                dialog->grab().save(screenshotPath);
            app.quit();
        });
        return app.exec();
    }

    MainWindow window;
    if (windowSize.isValid())
        window.resize(windowSize);
    window.show();
    if (windowed) {
        window.setWindowState(Qt::WindowNoState);
        if (windowSize.isValid())
            window.resize(windowSize);
    }

    if (!pageId.isEmpty())
        window.showPage(pageId);

    if (runSample) {
        QTimer::singleShot(120, &window, [&window, pageId] {
            if (AlgorithmPage *page = window.page(pageId.isEmpty() ? QStringLiteral("hspa") : pageId)) {
                QMetaObject::invokeMethod(page, "loadSample", Qt::DirectConnection);
                QMetaObject::invokeMethod(page, "runAlgorithm", Qt::DirectConnection);
            }
        });
    }

    if (showGantt) {
        QTimer::singleShot(900, &window, [&window, pageId] {
            if (AlgorithmPage *page = window.page(pageId.isEmpty() ? QStringLiteral("hspa") : pageId)) {
                const auto tabsList = page->findChildren<QTabWidget *>();
                for (QTabWidget *tabs : tabsList) {
                    for (int i = 0; i < tabs->count(); ++i) {
                        if (tabs->tabText(i).contains(QStringLiteral("甘特图")))
                            tabs->setCurrentIndex(i);
                    }
                }
            }
        });
    }

    if (!screenshotPath.isEmpty()) {
        QTimer::singleShot(1800, &app, [&window, &app, screenshotPath] {
            window.grab().save(screenshotPath);
            app.quit();
        });
    }

    return app.exec();
}
