#include "algorithm_runner.h"
#include "taskset.h"

#include <fstream>
#include <iostream>
#include <map>
#include <string>

namespace {

struct Case {
    std::string id;
    std::string sample;
    embedded::InputMode mode;
};

int smokeTest(const std::string &samplesDirectory)
{
    const std::map<std::string, Case> cases = {
        {"taspa", {"taspa", "taspa.txt", embedded::InputMode::TaskPriority}},
        {"muppa", {"muppa", "muppa.txt", embedded::InputMode::MultiProcessor}},
        {"mmm", {"mmm", "mmm.txt", embedded::InputMode::ModulePartition}},
        {"kl", {"kl", "kl.txt", embedded::InputMode::GraphPartition}},
        {"hspa", {"hspa", "hspa.txt", embedded::InputMode::HardwareSoftware}},
        {"hspa-cp", {"hspa-cp", "hspa.txt", embedded::InputMode::HardwareSoftware}},
        {"hspa-ga", {"hspa-ga", "hspa.txt", embedded::InputMode::HardwareSoftware}},
    };

    int failures = 0;
    for (const auto &entry : cases) {
        const Case &test = entry.second;
        const std::string path = samplesDirectory + "/" + test.sample;
        const embedded::ParseResult parsed = embedded::parseTaskSetFile(path, test.mode);
        if (!parsed.ok) {
            std::cerr << "[FAIL] " << test.id << ": " << parsed.error << "\n";
            ++failures;
            continue;
        }

        std::string error;
        const embedded::CoreResult result = embedded::runCoreAlgorithm(test.id, parsed.data, &error);
        if (!error.empty() || (result.text.empty() && result.dotSource.empty())) {
            std::cerr << "[FAIL] " << test.id << ": " << (error.empty() ? "empty result" : error) << "\n";
            ++failures;
            continue;
        }

        std::cout << "[ OK ] " << test.id << " text=" << result.text.size()
                  << " dot=" << result.dotSource.size()
                  << " gantt=" << result.ganttInfo.size() << "\n";
    }
    return failures == 0 ? 0 : 1;
}

void printUsage(const char *program)
{
    std::cout << "Usage:\n"
              << "  " << program << " --algo <id> --file <task.txt> [--dot <graph.dot>] [--text <result.txt>]\n"
              << "  " << program << " --smoke-test --samples <directory>\n"
              << "  " << program << " --list\n\n"
              << "Algorithms: taspa, muppa, mmm, kl, hspa, hspa-cp, hspa-ga\n";
}

embedded::InputMode modeForAlgorithm(const std::string &id)
{
    if (id == "taspa")
        return embedded::InputMode::TaskPriority;
    if (id == "muppa")
        return embedded::InputMode::MultiProcessor;
    if (id == "mmm")
        return embedded::InputMode::ModulePartition;
    if (id == "kl")
        return embedded::InputMode::GraphPartition;
    return embedded::InputMode::HardwareSoftware;
}

} // namespace

int main(int argc, char **argv)
{
    if (argc <= 1) {
        printUsage(argv[0]);
        return 2;
    }

    std::string algorithm;
    std::string file;
    std::string dotFile;
    std::string textFile;
    std::string samples;
    bool smoke = false;
    bool list = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto value = [&](std::string *target) {
            if (i + 1 >= argc) {
                std::cerr << "Missing value for " << arg << "\n";
                return false;
            }
            *target = argv[++i];
            return true;
        };

        if (arg == "--algo")
            value(&algorithm);
        else if (arg == "--file")
            value(&file);
        else if (arg == "--dot")
            value(&dotFile);
        else if (arg == "--text")
            value(&textFile);
        else if (arg == "--samples")
            value(&samples);
        else if (arg == "--smoke-test")
            smoke = true;
        else if (arg == "--list")
            list = true;
        else if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            return 0;
        } else {
            std::cerr << "Unknown option: " << arg << "\n";
            printUsage(argv[0]);
            return 2;
        }
    }

    if (list) {
        std::cout << "taspa\nmuppa\nmmm\nkl\nhspa\nhspa-cp\nhspa-ga\n";
        return 0;
    }

    if (smoke)
        return smokeTest(samples.empty() ? "resources/samples" : samples);

    if (algorithm.empty() || file.empty()) {
        printUsage(argv[0]);
        return 2;
    }

    const embedded::ParseResult parsed = embedded::parseTaskSetFile(file, modeForAlgorithm(algorithm));
    if (!parsed.ok) {
        std::cerr << parsed.error << "\n";
        return 1;
    }

    std::string error;
    const embedded::CoreResult result = embedded::runCoreAlgorithm(algorithm, parsed.data, &error);
    if (!error.empty()) {
        std::cerr << error << "\n";
        return 1;
    }

    std::cout << result.text << "\n";

    if (!dotFile.empty()) {
        std::ofstream dot(dotFile, std::ios::binary);
        if (!dot) {
            std::cerr << "Cannot write " << dotFile << "\n";
            return 1;
        }
        dot << result.dotSource;
    }

    if (!textFile.empty()) {
        std::ofstream text(textFile, std::ios::binary);
        if (!text) {
            std::cerr << "Cannot write " << textFile << "\n";
            return 1;
        }
        text << result.text;
    }

    return 0;
}
