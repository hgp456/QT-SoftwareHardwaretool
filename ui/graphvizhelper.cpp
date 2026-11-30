#include "graphvizhelper.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

namespace {

QString executableName()
{
#ifdef Q_OS_WIN
    return QStringLiteral("dot.exe");
#else
    return QStringLiteral("dot");
#endif
}

} // namespace

QString findDotExecutable()
{
    const QString fromEnvironment = qEnvironmentVariable("GRAPHVIZ_DOT");
    if (!fromEnvironment.isEmpty() && QFileInfo::exists(fromEnvironment))
        return fromEnvironment;

    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList localCandidates = {
        appDir + QLatin1Char('/') + executableName(),
        appDir + QStringLiteral("/Graphviz/bin/") + executableName(),
        appDir + QStringLiteral("/../Resources/Graphviz/bin/") + executableName(),
    };
    for (const QString &candidate : localCandidates) {
        if (QFileInfo::exists(candidate))
            return candidate;
    }

    const QString fromPath = QStandardPaths::findExecutable(QStringLiteral("dot"));
    if (!fromPath.isEmpty())
        return fromPath;

#ifdef Q_OS_WIN
    const QStringList windowsCandidates = {
        QStringLiteral("C:/Program Files/Graphviz/bin/dot.exe"),
        QStringLiteral("C:/Program Files (x86)/Graphviz/bin/dot.exe"),
    };
    for (const QString &candidate : windowsCandidates) {
        if (QFileInfo::exists(candidate))
            return candidate;
    }
#elif defined(Q_OS_MACOS)
    const QStringList macCandidates = {
        QStringLiteral("/opt/homebrew/bin/dot"),
        QStringLiteral("/usr/local/bin/dot"),
    };
    for (const QString &candidate : macCandidates) {
        if (QFileInfo::exists(candidate))
            return candidate;
    }
#else
    const QStringList linuxCandidates = {
        QStringLiteral("/usr/bin/dot"),
        QStringLiteral("/usr/local/bin/dot"),
    };
    for (const QString &candidate : linuxCandidates) {
        if (QFileInfo::exists(candidate))
            return candidate;
    }
#endif

    return {};
}

DotRenderResult renderDot(const QString &dotSource)
{
    DotRenderResult result;
    result.dotSource = dotSource;

    const QString dot = findDotExecutable();
    if (dot.isEmpty()) {
        result.error = QStringLiteral("未找到 Graphviz 的 dot 程序。\n"
                                      "请安装 Graphviz，或设置环境变量 GRAPHVIZ_DOT 指向 dot 可执行文件。");
        return result;
    }

    QProcess process;
    process.setProgram(dot);
    process.setArguments({QStringLiteral("-Tsvg")});
    process.start();

    if (!process.waitForStarted(5000)) {
        result.error = QStringLiteral("无法启动 Graphviz：%1").arg(process.errorString());
        return result;
    }

    process.write(dotSource.toUtf8());
    process.closeWriteChannel();

    if (!process.waitForFinished(20000)) {
        process.kill();
        process.waitForFinished(2000);
        result.error = QStringLiteral("Graphviz 渲染超时（20 秒）");
        return result;
    }

    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        const QString stderrText = QString::fromUtf8(process.readAllStandardError()).trimmed();
        result.error = QStringLiteral("Graphviz 渲染失败（退出码 %1）%2")
                           .arg(process.exitCode())
                           .arg(stderrText.isEmpty() ? QString() : QStringLiteral("\n") + stderrText);
        return result;
    }

    result.svg = process.readAllStandardOutput();
    if (result.svg.isEmpty()) {
        result.error = QStringLiteral("Graphviz 未返回 SVG 内容");
        return result;
    }

    result.ok = true;
    return result;
}
