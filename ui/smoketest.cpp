#include "smoketest.h"

#include "algorithm_runner.h"
#include "taskset.h"

#include <QFile>
#include <QTextStream>

namespace {

struct SmokeCase {
    const char *id;
    const char *resource;
    embedded::InputMode mode;
};

} // namespace

int runSmokeTest()
{
    const SmokeCase cases[] = {
        {"taspa", ":/samples/taspa.txt", embedded::InputMode::TaskPriority},
        {"muppa", ":/samples/muppa.txt", embedded::InputMode::MultiProcessor},
        {"mmm", ":/samples/mmm.txt", embedded::InputMode::ModulePartition},
        {"kl", ":/samples/kl.txt", embedded::InputMode::GraphPartition},
        {"hspa", ":/samples/hspa.txt", embedded::InputMode::HardwareSoftware},
        {"hspa-cp", ":/samples/hspa.txt", embedded::InputMode::HardwareSoftware},
        {"hspa-ga", ":/samples/hspa.txt", embedded::InputMode::HardwareSoftware},
    };

    QTextStream out(stdout);
    int failures = 0;

    for (const SmokeCase &test : cases) {
        QFile file(QString::fromLatin1(test.resource));
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            out << "[FAIL] " << test.id << ": cannot open " << test.resource << "\n";
            ++failures;
            continue;
        }

        const embedded::ParseResult parsed = embedded::parseTaskSetText(file.readAll().toStdString(), test.mode);
        if (!parsed.ok) {
            out << "[FAIL] " << test.id << ": " << QString::fromStdString(parsed.error) << "\n";
            ++failures;
            continue;
        }

        std::string error;
        const embedded::CoreResult result = embedded::runCoreAlgorithm(test.id, parsed.data, &error);
        if (!error.empty() || (result.text.empty() && result.dotSource.empty())) {
            out << "[FAIL] " << test.id << ": "
                << (error.empty() ? QStringLiteral("empty result") : QString::fromStdString(error)) << "\n";
            ++failures;
            continue;
        }

        out << "[ OK ] " << test.id
            << " text=" << result.text.size()
            << " dot=" << result.dotSource.size()
            << " gantt=" << result.ganttInfo.size() << "\n";
    }

    return failures == 0 ? 0 : 1;
}
