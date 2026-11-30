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
    bool isReady() const { return ready_; }

private:
    QString ensureDocumentation(QString *error) const;
    QString ensureCollection(QString *error) const;
    static QString copyResource(const QString &resource, const QString &fileName, QString *error);

    QHelpEngine *engine_ = nullptr;
    QTextBrowser *browser_ = nullptr;
    bool ready_ = false;
};

#endif // EMBEDDED_TOOL_HELPDIALOG_H
