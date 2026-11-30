#ifndef EMBEDDED_TOOL_GRAPHVIZHELPER_H
#define EMBEDDED_TOOL_GRAPHVIZHELPER_H

#include <QByteArray>
#include <QString>

struct DotRenderResult {
    bool ok = false;
    QString error;
    QByteArray svg;
    QString dotSource;
};

/**
 * Render a Graphviz DOT document to SVG without touching the working
 * directory. The executable is discovered from GRAPHVIZ_DOT, the application
 * directory, PATH and the usual Homebrew / Graphviz install locations.
 */
DotRenderResult renderDot(const QString &dotSource);
QString findDotExecutable();

#endif // EMBEDDED_TOOL_GRAPHVIZHELPER_H
