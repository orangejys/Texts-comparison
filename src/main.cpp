#include "FileReader.h"
#include "Logger.h"
#include "SequentialComparator.h"
#include "ParallelComparator.h"

#include <chrono>
#include <cmath>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

namespace {
    struct Options {
        std::string folder = "data";
        int shingleSize = 3;
        double threshold = 0.5;
        std::string output = "results.csv";
        std::string log = "log.txt";
        bool help = false;
    };

    Options parseOptions(int argc, char* argv[])
    {
        Options options;

        for (int i = 1; i < argc; ++i) {
            const std::string argument = argv[i];

            if (
                argument == "--help" ||
                argument == "-h"
            ) {
                options.help = true;
                continue;
            }

            if (
                argument != "--folder" &&
                argument != "--shingle-size" &&
                argument != "--threshold" &&
                argument != "--output" &&
                argument != "--log"
            ) {
                throw std::invalid_argument(
                    "Unknown option: " + argument
                );
            }

            if (i + 1 >= argc) {
                throw std::invalid_argument(
                    "Missing value for " + argument
                );
            }

            const std::string value = argv[++i];

            if (
                value.empty() ||
                value.rfind("--", 0) == 0
            ) {
                throw std::invalid_argument(
                    "Missing value for " + argument
                );
            }

            if (argument == "--folder") {
                options.folder = value;
            }
            else if (argument == "--output") {
                options.output = value;
            }
            else if (argument == "--log") {
                options.log = value;
            }
            else {
                std::size_t parsed = 0;

                try {
                    if (argument == "--shingle-size") {
                        options.shingleSize =
                            std::stoi(value, &parsed);

                        if (
                            parsed != value.size() ||
                            options.shingleSize <= 0
                        ) {
                            throw std::invalid_argument("size");
                        }
                    }
                    else {
                        options.threshold =
                            std::stod(value, &parsed);

                        if (
                            parsed != value.size() ||
                            !std::isfinite(options.threshold) ||
                            options.threshold < 0 ||
                            options.threshold > 1
                        ) {
                            throw std::invalid_argument(
                                "threshold"
                            );
                        }
                    }
                }
                catch (const std::exception&) {
                    throw std::invalid_argument(
                        "Invalid value for " +
                        argument + ": " + value
                    );
                }
            }
        }

        return options;
    }

    void validatePaths(const Options& options)
    {
        const auto folder =
            fs::weakly_canonical(
                fs::absolute(options.folder)
            );

        if (!fs::is_directory(folder)) {
            throw std::runtime_error(
                "Input folder does not exist: " +
                options.folder
            );
        }

        const auto output =
            fs::weakly_canonical(
                fs::absolute(options.output)
            );

        const auto log =
            fs::weakly_canonical(
                fs::absolute(options.log)
            );

        if (
            output == log ||
            (
                fs::exists(output) &&
                fs::exists(log) &&
                fs::equivalent(output, log)
            )
        ) {
            throw std::invalid_argument(
                "CSV output and log must be different files"
            );
        }

        for (const auto& destination : {output, log}) {
            const auto extension =
                destination.extension().string();

            if (
                destination.parent_path() == folder &&
                (
                    extension == ".txt" ||
                    extension == ".TXT"
                )
            ) {
                throw std::invalid_argument(
                    "Do not save a .txt log/output "
                    "inside the input folder"
                );
            }

            if (fs::exists(destination)) {
                for (
                    const auto& entry :
                    fs::directory_iterator(folder)
                ) {
                    const auto ext =
                        entry.path().extension().string();

                    if (
                        entry.is_regular_file() &&
                        (ext == ".txt" || ext == ".TXT") &&
                        fs::equivalent(
                            destination,
                            entry.path()
                        )
                    ) {
                        throw std::invalid_argument(
                            "Output/log must not "
                            "overwrite an input document"
                        );
                    }
                }
            }
        }
    }

    void printHelp()
    {
        std::cout
            << "Text comparison (sequential, C++17)\n"
            << "Usage: Texts_comparison [options]\n"
            << "  --folder PATH       Input folder "
               "(default: data), non-recursive\n"
            << "  --shingle-size N    Words per shingle, "
               "N > 0 (default: 3)\n"
            << "  --threshold X       Minimum similarity "
               "in [0,1] (default: 0.5)\n"
            << "  --output PATH       CSV file, "
               "overwritten (default: results.csv)\n"
            << "  --log PATH          Log file, "
               "appended (default: log.txt)\n"
            << "  --help              Show this help\n"
            << "Input: .txt / .TXT files with ASCII content; "
               "a UTF-8 BOM is accepted.\n";
    }
}

int main(int argc, char* argv[])
{
    bool loggerReady = false;

    try {
        const auto options = parseOptions(argc, argv);

        if (options.help) {
            printHelp();
            return 0;
        }

        validatePaths(options);

        Logger::setFilePath(options.log);
        loggerReady = true;

        Logger::info("Program started; mode=parallel; threads=2");

        const auto loadStart =
            std::chrono::steady_clock::now();

        const auto documents =
            loadDocuments(
                options.folder,
                options.shingleSize
            );

        const auto compareStart =
            std::chrono::steady_clock::now();

        const auto results =
        compareDocumentsParallel(
            documents,
            options.threshold
        );  

        const auto compareEnd =
            std::chrono::steady_clock::now();

        std::cout
            << "\nMatching pairs "
               "(similarity >= threshold):\n";

        if (results.empty()) {
            std::cout << "No matching pairs.\n";
        }

        std::cout
            << std::fixed
            << std::setprecision(2);

        for (const auto& result : results) {
            std::cout
                << result.firstFile
                << " <-> "
                << result.secondFile
                << ": "
                << result.similarity * 100.0
                << "%\n";
        }

        const auto pairs = buildComparisonPairs(documents.size());

        std::cout << "Comparison tasks: " << pairs.size() << '\n';

        for (const auto& pair : pairs) {
            std::cout
                << pair.first
                << ' '
                << pair.second
                << '\n';
        }


        const std::size_t middle = pairs.size() / 2;

        const auto firstPart = compareRange(
            documents,
            pairs,
            0,
            middle,
            options.threshold
        );

        const auto secondPart = compareRange(

            documents,
            pairs,
            middle,
            pairs.size(),
            options.threshold


        );

        std::cout << "First range matches: " << firstPart.size() << "\n";

        std::cout << "Second range matches: " << secondPart.size() << "\n";






        saveResultsCsv(results, options.output);

        const double preparationMs =
            std::chrono::duration<double, std::milli>(
                compareStart - loadStart
            ).count();

        const double comparisonMs =
            std::chrono::duration<double, std::milli>(
                compareEnd - compareStart
            ).count();

        if (documents.size() < 2) {
            Logger::info(
                "At least two documents are "
                "needed for pair comparisons"
            );
        }

        Logger::info(
            "Preparation time (ms): " +
            std::to_string(preparationMs)
        );

        Logger::info(
            "Comparison time including start/end logs (ms): " +
            std::to_string(comparisonMs)
        );

        Logger::info("Program finished successfully");

        return 0;
    }
    catch (const std::exception& error) {
        if (loggerReady) {
            try {
                Logger::error(error.what());
            }
            catch (const std::exception&) {
                std::cerr
                    << "ERROR: "
                    << error.what()
                    << '\n';
            }
        }
        else {
            std::cerr
                << "ERROR: "
                << error.what()
                << '\n';
        }

        return 1;
    }
}