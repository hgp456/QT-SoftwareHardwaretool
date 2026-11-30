#ifndef EMBEDDED_TOOL_HELPDIALOG_H
#define EMBEDDED_TOOL_HELPDIALOG_H

#include <QDialog>

class QHelpEngine;
class QTextBrowser;

/** In-app help browser backed by the bundled Qt compressed help file. */
class HelpDialog : public QDialog
{
public:
    explicit HelpDialog(QWidget *parent = nullptr);

private:
    QString ensureDocumentation(QString *error) const;

    QHelpEngine *engine_ = nullptr;
    QTextBrowser *browser_ = nullptr;
};

#endif // EMBEDDED_TOOL_HELPDIALOG_H
