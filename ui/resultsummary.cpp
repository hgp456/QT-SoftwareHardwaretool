#include "resultsummary.h"

#include "theme.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QVBoxLayout>

namespace {

QLabel *makeChip(const QString &text, QWidget *parent)
{
    auto *chip = new QLabel(text, parent);
    chip->setObjectName(QStringLiteral("taskChip"));
    chip->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    return chip;
}

} // namespace

ResultSummary::ResultSummary(QWidget *parent)
    : QScrollArea(parent)
{
    setObjectName(QStringLiteral("summaryScroll"));
    setWidgetResizable(true);
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    content_ = new QWidget(this);
    content_->setObjectName(QStringLiteral("summaryContent"));
    layout_ = new QVBoxLayout(content_);
    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->setSpacing(12);
    setWidget(content_);
}

void ResultSummary::clear()
{
    while (QLayoutItem *item = layout_->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    report_ = {};
    metricColumns_ = groupColumns_ = chipColumns_ = 0;
}

ResultSummary::Report ResultSummary::parse(const QString &text) const
{
    Report report;
    const QStringList lines = text.split(QLatin1Char('\n'));
    int currentGroup = -1;

    static const QRegularExpression coreRe(QStringLiteral("^Core\\s*(\\d+)\\s*:?$"),
                                           QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression fpgaRe(QStringLiteral("^FPGA\\s*Channel\\s*(\\d+)\\s*:?$"),
                                           QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression clusterRe(QStringLiteral("^cluster\\s+(\\d+)\\s*$"),
                                              QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression unionRe(QStringLiteral("^union(\\d+)\\s*:\\s*(.*)$"),
                                            QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression busyRe(QStringLiteral("Busy\\s*Rate\\s*=\\s*(\\d+)\\s*/\\s*(\\d+)"),
                                           QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression taskRe(QStringLiteral("\\btask\\s+(\\d+)"),
                                           QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression numbersRe(QStringLiteral("^[\\d\\s,]+$"));
    static const QRegularExpression pairRe(QStringLiteral("\\bT(\\d+)\\s+(\\d+)"));

    auto ensureGroup = [&](const QString &title) {
        for (int i = 0; i < report.groups.size(); ++i) {
            if (report.groups[i].title.compare(title, Qt::CaseInsensitive) == 0) {
                currentGroup = i;
                return i;
            }
        }
        Group group;
        group.title = title;
        report.groups.append(group);
        currentGroup = report.groups.size() - 1;
        return currentGroup;
    };

    auto addMetric = [&](const QString &label, const QString &value) {
        for (auto &metric : report.metrics) {
            if (metric.first == label) {
                metric.second = value;
                return;
            }
        }
        report.metrics.append({label, value});
    };

    for (const QString &raw : lines) {
        const QString line = raw.trimmed();
        if (line.isEmpty())
            continue;

        QRegularExpressionMatch match = coreRe.match(line);
        if (match.hasMatch()) {
            ensureGroup(QStringLiteral("Core %1").arg(match.captured(1)));
            continue;
        }
        match = fpgaRe.match(line);
        if (match.hasMatch()) {
            ensureGroup(QStringLiteral("FPGA %1").arg(match.captured(1)));
            continue;
        }
        match = clusterRe.match(line);
        if (match.hasMatch()) {
            ensureGroup(QStringLiteral("Cluster %1").arg(match.captured(1)));
            continue;
        }
        match = unionRe.match(line);
        if (match.hasMatch()) {
            const int index = ensureGroup(QStringLiteral("Union %1").arg(match.captured(1)));
            report.groups[index].chips.clear();
            for (const QString &token : match.captured(2).split(QRegularExpression(QStringLiteral("\\s+")),
                                                                Qt::SkipEmptyParts)) {
                report.groups[index].chips << token;
            }
            continue;
        }
        match = busyRe.match(line);
        if (match.hasMatch() && currentGroup >= 0) {
            report.groups[currentGroup].busy = match.captured(1).toInt();
            report.groups[currentGroup].total = match.captured(2).toInt();
            continue;
        }

        bool taskLine = false;
        auto taskIt = taskRe.globalMatch(line);
        while (taskIt.hasNext()) {
            const auto task = taskIt.next();
            if (currentGroup >= 0) {
                report.groups[currentGroup].chips << QStringLiteral("T%1").arg(task.captured(1));
                taskLine = true;
            }
        }
        if (taskLine)
            continue;

        if (currentGroup >= 0 && report.groups[currentGroup].title.startsWith(QStringLiteral("Cluster"))
            && numbersRe.match(line).hasMatch()) {
            for (const QString &token : line.split(QRegularExpression(QStringLiteral("[,\\s]+")),
                                                   Qt::SkipEmptyParts)) {
                report.groups[currentGroup].chips << QStringLiteral("T%1").arg(token);
            }
            continue;
        }

        QStringList pairs;
        auto pairIt = pairRe.globalMatch(line);
        while (pairIt.hasNext()) {
            const auto pair = pairIt.next();
            pairs << QStringLiteral("T%1 · %2").arg(pair.captured(1), pair.captured(2));
        }
        if (pairs.size() >= 2) {
            report.sequence = pairs;
            continue;
        }

        static const QVector<QPair<QRegularExpression, QString>> metricPatterns = {
            {QRegularExpression(QStringLiteral("Runtime\\s*:\\s*(\\d+)"),
                                QRegularExpression::CaseInsensitiveOption), QStringLiteral("调度长度")},
            {QRegularExpression(QStringLiteral("SquareUsed\\s*:\\s*(\\d+)"),
                                QRegularExpression::CaseInsensitiveOption), QStringLiteral("硬件面积")},
            {QRegularExpression(QStringLiteral("cost\\s*=\\s*(\\d+)"),
                                QRegularExpression::CaseInsensitiveOption), QStringLiteral("通信代价")},
            {QRegularExpression(QStringLiteral("CommCost\\s*:\\s*(\\d+)"),
                                QRegularExpression::CaseInsensitiveOption), QStringLiteral("通信代价")},
            {QRegularExpression(QStringLiteral("OriCommCost\\s*:\\s*(\\d+)"),
                                QRegularExpression::CaseInsensitiveOption), QStringLiteral("初始代价")},
            {QRegularExpression(QStringLiteral("maxG\\s*:\\s*(-?\\d+)"),
                                QRegularExpression::CaseInsensitiveOption), QStringLiteral("最大增益")},
            {QRegularExpression(QStringLiteral("Fitness of beta\\s*:\\s*([-\\d.]+)"),
                                QRegularExpression::CaseInsensitiveOption), QStringLiteral("适应度")},
        };

        bool metricLine = false;
        for (const auto &pattern : metricPatterns) {
            const auto metricMatch = pattern.first.match(line);
            if (metricMatch.hasMatch()) {
                addMetric(pattern.second, metricMatch.captured(1));
                metricLine = true;
                break;
            }
        }
        if (metricLine)
            continue;

        report.notes << line;
    }

    return report;
}

void ResultSummary::addMetricCard(const QString &label, const QString &value)
{
    auto *card = new QFrame(content_);
    card->setProperty("summaryMetric", true);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 10, 14, 10);
    layout->setSpacing(1);

    auto *valueLabel = new QLabel(value, card);
    valueLabel->setObjectName(QStringLiteral("metricValue"));
    layout->addWidget(valueLabel);

    auto *labelWidget = new QLabel(label, card);
    labelWidget->setObjectName(QStringLiteral("metricLabel"));
    layout->addWidget(labelWidget);

    layout_->addWidget(card);
}

void ResultSummary::addGroupCard(const Group &group)
{
    auto *card = new QFrame(content_);
    card->setProperty("summaryGroup", true);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(8);

    auto *header = new QHBoxLayout;
    header->setSpacing(8);
    header->addWidget(makePinStrip(3, card));
    auto *title = new QLabel(group.title, card);
    title->setObjectName(QStringLiteral("groupTitle"));
    header->addWidget(title);
    header->addStretch();
    if (group.total > 0) {
        const int percent = qRound(100.0 * group.busy / group.total);
        auto *pill = new QLabel(QStringLiteral("%1/%2 · %3%").arg(group.busy).arg(group.total).arg(percent), card);
        pill->setObjectName(QStringLiteral("busyPill"));
        header->addWidget(pill);
    }
    layout->addLayout(header);

    if (group.total > 0) {
        auto *bar = new QProgressBar(card);
        bar->setObjectName(QStringLiteral("busyBar"));
        bar->setRange(0, group.total);
        bar->setValue(group.busy);
        bar->setTextVisible(false);
        bar->setFixedHeight(6);
        layout->addWidget(bar);
    }

    if (!group.chips.isEmpty()) {
        auto *chips = new QGridLayout;
        chips->setContentsMargins(0, 2, 0, 0);
        chips->setHorizontalSpacing(5);
        chips->setVerticalSpacing(5);
        for (int i = 0; i < group.chips.size(); ++i)
            chips->addWidget(makeChip(group.chips[i], card), i / 6, i % 6);
        layout->addLayout(chips);
    }

    layout_->addWidget(card);
}

void ResultSummary::addSequenceCard(const QStringList &sequence)
{
    auto *card = new QFrame(content_);
    card->setProperty("summaryGroup", true);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(8);

    auto *header = new QHBoxLayout;
    header->setSpacing(8);
    header->addWidget(makePinStrip(3, card));
    auto *title = new QLabel(QStringLiteral("优先级顺序"), card);
    title->setObjectName(QStringLiteral("groupTitle"));
    header->addWidget(title);
    header->addStretch();
    layout->addLayout(header);

    auto *chips = new QGridLayout;
    chips->setHorizontalSpacing(5);
    chips->setVerticalSpacing(5);
    for (int i = 0; i < sequence.size(); ++i)
        chips->addWidget(makeChip(sequence[i], card), i / 8, i % 8);
    layout->addLayout(chips);
    layout_->addWidget(card);
}

void ResultSummary::addNotes(const QStringList &notes)
{
    if (notes.isEmpty())
        return;

    auto *card = new QFrame(content_);
    card->setProperty("summaryNotes", true);
    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 10, 14, 10);
    auto *label = new QLabel(notes.join(QLatin1Char('\n')), card);
    label->setObjectName(QStringLiteral("summaryNote"));
    label->setWordWrap(true);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(label);
    layout_->addWidget(card);
}

void ResultSummary::render(const Report &report)
{
    rendering_ = true;
    const int available = viewport()->width() > 0 ? viewport()->width() : width();
    metricColumns_ = available >= 620 ? 4 : (available >= 380 ? 2 : 1);
    groupColumns_ = available >= 420 ? 2 : 1;
    chipColumns_ = available >= 900 ? 8 : (available >= 560 ? 5 : 4);

    if (!report.metrics.isEmpty()) {
        auto *metrics = new QGridLayout;
        metrics->setContentsMargins(0, 0, 0, 0);
        metrics->setHorizontalSpacing(10);
        metrics->setVerticalSpacing(10);
        for (int i = 0; i < report.metrics.size(); ++i) {
            auto *card = new QFrame(content_);
            card->setProperty("summaryMetric", true);
            auto *layout = new QVBoxLayout(card);
            layout->setContentsMargins(12, 7, 12, 7);
            layout->setSpacing(0);
            auto *value = new QLabel(report.metrics[i].second, card);
            value->setObjectName(QStringLiteral("metricValue"));
            layout->addWidget(value);
            auto *label = new QLabel(report.metrics[i].first, card);
            label->setObjectName(QStringLiteral("metricLabel"));
            layout->addWidget(label);
            metrics->addWidget(card, i / metricColumns_, i % metricColumns_);
        }
        layout_->addLayout(metrics);
    }

    if (!report.sequence.isEmpty())
        addSequenceCard(report.sequence);

    if (!report.groups.isEmpty()) {
        auto *groups = new QGridLayout;
        groups->setContentsMargins(0, 0, 0, 0);
        groups->setHorizontalSpacing(10);
        groups->setVerticalSpacing(10);
        for (int i = 0; i < report.groups.size(); ++i) {
            auto *card = new QFrame(content_);
            card->setProperty("summaryGroup", true);
            auto *layout = new QVBoxLayout(card);
            layout->setContentsMargins(10, 8, 10, 8);
            layout->setSpacing(5);

            auto *header = new QHBoxLayout;
            header->setSpacing(8);
            header->addWidget(makePinStrip(3, card));
            auto *title = new QLabel(report.groups[i].title, card);
            title->setObjectName(QStringLiteral("groupTitle"));
            header->addWidget(title);
            header->addStretch();
            if (report.groups[i].total > 0) {
                const int percent = qRound(100.0 * report.groups[i].busy / report.groups[i].total);
                auto *pill = new QLabel(QStringLiteral("%1/%2 · %3%")
                                            .arg(report.groups[i].busy)
                                            .arg(report.groups[i].total)
                                            .arg(percent),
                                        card);
                pill->setObjectName(QStringLiteral("busyPill"));
                header->addWidget(pill);
            }
            layout->addLayout(header);

            if (report.groups[i].total > 0) {
                auto *bar = new QProgressBar(card);
                bar->setObjectName(QStringLiteral("busyBar"));
                bar->setRange(0, report.groups[i].total);
                bar->setValue(report.groups[i].busy);
                bar->setTextVisible(false);
                bar->setFixedHeight(5);
                layout->addWidget(bar);
            }

            if (!report.groups[i].chips.isEmpty()) {
                auto *chips = new QGridLayout;
                chips->setContentsMargins(0, 2, 0, 0);
                chips->setHorizontalSpacing(4);
                chips->setVerticalSpacing(4);
                for (int c = 0; c < report.groups[i].chips.size(); ++c)
                    chips->addWidget(makeChip(report.groups[i].chips[c], card), c / chipColumns_, c % chipColumns_);
                layout->addLayout(chips);
            }

            groups->addWidget(card, i / groupColumns_, i % groupColumns_);
        }
        layout_->addLayout(groups);
    }

    addNotes(report.notes);

    if (report.metrics.isEmpty() && report.groups.isEmpty() && report.sequence.isEmpty() && report.notes.isEmpty()) {
        addNotes({QStringLiteral("没有可结构化的文本输出。")});
    }

    layout_->addStretch();
    rendering_ = false;
}

void ResultSummary::resizeEvent(QResizeEvent *event)
{
    QScrollArea::resizeEvent(event);
    if (rendering_ || report_.metrics.isEmpty() && report_.groups.isEmpty() && report_.sequence.isEmpty()
        && report_.notes.isEmpty())
        return;

    const int available = viewport()->width() > 0 ? viewport()->width() : width();
    const int metrics = available >= 620 ? 4 : (available >= 380 ? 2 : 1);
    const int groups = available >= 420 ? 2 : 1;
    const int chips = available >= 900 ? 8 : (available >= 560 ? 5 : 4);
    if (metrics == metricColumns_ && groups == groupColumns_ && chips == chipColumns_)
        return;

    const Report report = report_;
    clear();
    render(report);
}

void ResultSummary::setText(const QString &text)
{
    clear();
    report_ = parse(text);
    render(report_);
    content_->adjustSize();
}

int ResultSummary::preferredHeight() const
{
    return content_->sizeHint().height();
}
