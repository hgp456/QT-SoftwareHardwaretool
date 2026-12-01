#ifndef EMBEDDED_TOOL_ALGORITHMPAGE_H
#define EMBEDDED_TOOL_ALGORITHMPAGE_H

#include "taskset.h"

#include <QWidget>

class QFrame;
class QResizeEvent;
class QShowEvent;
class QSplitter;
class QTabWidget;

class QLabel;
class QPushButton;
class ResultView;
class TaskInputPanel;

struct AlgorithmSpec {
    QString id;
    QString title;
    QString description;
    QString sampleResource;
    QString tag;
    embedded::InputMode mode = embedded::InputMode::TaskPriority;
    bool supportsBatch = false;
    bool placeholder = false;
};

/** One algorithm workspace: reusable input form on the left, result view on the right. */
class AlgorithmPage : public QWidget
{
    Q_OBJECT

public:
    explicit AlgorithmPage(const AlgorithmSpec &spec, QWidget *parent = nullptr);

    const AlgorithmSpec &spec() const { return spec_; }

private slots:
    void importFile();
    void loadSample();
    void runAlgorithm();
    void runBatch();
    void clearAll();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    void buildUi();
    void applyResponsiveLayout(bool narrow);
    void setStatus(const QString &text, bool error = false);
    void runBatchFor(const QString &folder);

    AlgorithmSpec spec_;
    QSplitter *splitter_ = nullptr;
    QTabWidget *narrowTabs_ = nullptr;
    QFrame *inputCard_ = nullptr;
    TaskInputPanel *input_ = nullptr;
    ResultView *result_ = nullptr;
    QLabel *status_ = nullptr;
    QPushButton *runButton_ = nullptr;
    QPushButton *batchButton_ = nullptr;
    bool narrowMode_ = false;
};

#endif // EMBEDDED_TOOL_ALGORITHMPAGE_H
