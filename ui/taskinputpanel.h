#ifndef EMBEDDED_TOOL_TASKINPUTPANEL_H
#define EMBEDDED_TOOL_TASKINPUTPANEL_H

#include "taskset.h"

#include <QWidget>

class QComboBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QSpinBox;

/** Reusable task-input form shared by every algorithm page. */
class TaskInputPanel : public QWidget
{
public:
    explicit TaskInputPanel(QWidget *parent = nullptr);

    void setMode(embedded::InputMode mode);
    embedded::InputMode mode() const { return mode_; }

    void setValues(const embedded::TaskSet &taskSet);
    embedded::TaskSet values(QString *error) const;
    bool loadFile(const QString &path, QString *error);
    void clear();

    embedded::PartitionLink link() const;
    void setLink(embedded::PartitionLink link);

private:
    void updateVisibility();
    void setFieldVisible(QWidget *field, bool visible);

    embedded::InputMode mode_ = embedded::InputMode::TaskPriority;

    QFormLayout *form_ = nullptr;
    QSpinBox *coreCount_ = nullptr;
    QSpinBox *fpgaCount_ = nullptr;
    QSpinBox *taskCount_ = nullptr;
    QSpinBox *modulesNum_ = nullptr;
    QSpinBox *maxTasks_ = nullptr;
    QSpinBox *areaConstraint_ = nullptr;
    QLineEdit *softExec_ = nullptr;
    QLineEdit *hardExec_ = nullptr;
    QLineEdit *hardwareArea_ = nullptr;
    QLineEdit *releaseTime_ = nullptr;
    QComboBox *linkBox_ = nullptr;
    QPlainTextEdit *matrix_ = nullptr;
    QLabel *hint_ = nullptr;
};

#endif // EMBEDDED_TOOL_TASKINPUTPANEL_H
