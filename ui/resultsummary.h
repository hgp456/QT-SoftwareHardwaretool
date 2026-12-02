#ifndef EMBEDDED_TOOL_RESULTSUMMARY_H
#define EMBEDDED_TOOL_RESULTSUMMARY_H

#include <QScrollArea>

class QResizeEvent;
#include <QString>
#include <QStringList>
#include <QVector>

class QVBoxLayout;

/** Structured rendering of the algorithms' plain-text output. */
class ResultSummary : public QScrollArea
{
public:
    explicit ResultSummary(QWidget *parent = nullptr);

    void setText(const QString &text);
    void clear();
    int preferredHeight() const;

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    struct Group {
        QString title;
        int busy = 0;
        int total = 0;
        QStringList chips;
    };

    struct Report {
        QVector<QPair<QString, QString>> metrics;
        QVector<Group> groups;
        QStringList notes;
        QStringList sequence;
    };

    Report parse(const QString &text) const;
    void render(const Report &report);
    void addMetricCard(const QString &label, const QString &value);
    void addGroupCard(const Group &group);
    void addSequenceCard(const QStringList &sequence);
    void addNotes(const QStringList &notes);

    Report report_;
    int metricColumns_ = 0;
    int groupColumns_ = 0;
    int chipColumns_ = 0;
    bool rendering_ = false;

    QWidget *content_ = nullptr;
    QVBoxLayout *layout_ = nullptr;
};

#endif // EMBEDDED_TOOL_RESULTSUMMARY_H
