#ifndef EMBEDDED_TOOL_TASKINPUTPANEL_H
#define EMBEDDED_TOOL_TASKINPUTPANEL_H

#include "taskset.h"

#include <QWidget>

class QComboBox;
class QFrame;
class QHBoxLayout;
class QLabel;
class QSpinBox;
class QTableWidget;
class QTableWidgetItem;
class QTabWidget;

/** Task-set editor shared by every algorithm page. */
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
    struct Tile {
        QFrame *frame = nullptr;
        QSpinBox *spin = nullptr;
        QComboBox *combo = nullptr;
    };

    Tile makeSpinTile(const QString &label, int minimum, int maximum, int value);
    QWidget *makeTaskTab();
    QWidget *makeMatrixTab();
    void updateVisibility();
    void resizeTables(int taskCount, bool preserve);
    void styleMatrixCell(QTableWidgetItem *item);
    int readTaskValue(int row, int column, const QString &name, QString *error) const;
    void updateTableHeaders();

    embedded::InputMode mode_ = embedded::InputMode::TaskPriority;

    QFrame *paramStrip_ = nullptr;
    QHBoxLayout *paramRow_ = nullptr;
    QLabel *countLabel_ = nullptr;
    Tile coreCount_;
    Tile fpgaCount_;
    Tile taskCount_;
    Tile modulesNum_;
    Tile maxTasks_;
    Tile areaConstraint_;
    Tile link_;

    QTabWidget *tabs_ = nullptr;
    QTableWidget *taskTable_ = nullptr;
    QTableWidget *matrixTable_ = nullptr;
    QLabel *matrixHint_ = nullptr;
};

#endif // EMBEDDED_TOOL_TASKINPUTPANEL_H
