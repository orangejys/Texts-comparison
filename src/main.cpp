#include "FileReader.h"
#include "DocumentGenerator.h"
#include "Logger.h"
#include "ParallelComparator.h"
#include "SequentialComparator.h"

#include <chrono>
#include <cmath>
#include <exception>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

int main(int argc, char* argv[])
{
    try {
        // 1. Основные настройки.
        const std::string folder = "data";
        const std::string outputPath = "results.csv";

        const int shingleSize = 3;
        const double threshold = 0.5;

        std::string mode = "parallel";
        int threadCount = 4;

        bool quiet = false;
        bool verify = false;
        bool generate = false;

        // 2. Читаем параметры запуска.
        for (int i = 1; i < argc; ++i) {
            const std::string argument = argv[i];

            if (argument == "--help") {
                std::cout
                    << "Text comparison (C++17)\n"
                    << "  --mode sequential|parallel"
                       "  Default: parallel\n"
                    << "  --threads N"
                       "                 Positive integer; default: 4\n"
                    << "  --quiet"
                       "                     Disable INFO logs\n"
                    << "  --verify"
                       "                    Compare both implementations\n"
                    << "  --generate"
                       "                  Add 100 generated documents "
                       "to data and exit\n"
                    << "  --help"
                       "                      Show help\n"
                    << "Input: data/*.txt or *.TXT, "
                       "ASCII content.\n"
                    << "Output: results.csv (overwritten), "
                       "log.txt (appended).\n";

                return 0;
            }

            if (argument == "--quiet") {
                quiet = true;
                continue;
            }

            if (argument == "--verify") {
                verify = true;
                continue;
            }

            if (argument == "--generate") {
                generate = true;
                continue;
            }

            if (
                argument != "--mode" &&
                argument != "--threads"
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

            if (argument == "--mode") {
                mode = value;
            }
            else {
                try {
                    std::size_t parsed = 0;

                    threadCount = std::stoi(
                        value,
                        &parsed
                    );

                    if (
                        parsed != value.size() ||
                        threadCount <= 0
                    ) {
                        throw std::invalid_argument(
                            "Invalid integer"
                        );
                    }
                }
                catch (const std::exception&) {
                    throw std::invalid_argument(
                        "Invalid thread count: " + value
                    );
                }
            }
        }

        if (
            mode != "sequential" &&
            mode != "parallel"
        ) {
            throw std::invalid_argument(
                "Mode must be sequential or parallel"
            );
        }

        // 3. Настраиваем журнал.
        Logger::setQuiet(quiet);
        Logger::setFilePath("log.txt");

        Logger::info(
            "Program started; mode=" + mode
        );

        // Генерация — отдельная операция.
        // После неё программа завершается.
        if (generate) {
            const int documentCount = 100;
            const int wordsPerDocument = 1000;

            Logger::info(
                "Document generation started"
            );

            generateDocuments(
                folder,
                documentCount,
                wordsPerDocument
            );

            std::cout
                << "Generated documents: "
                << documentCount
                << "\nWords per document: "
                << wordsPerDocument
                << "\nFolder: "
                << folder
                << '\n';

            Logger::info(
                "Document generation finished"
            );

            Logger::info(
                "Program finished successfully"
            );

            return 0;
        }

        // 4. Загружаем документы.
        const auto documents = loadDocuments(
            folder,
            shingleSize
        );

        // 5. Выполняем выбранный вариант сравнения.
        const auto start =
            std::chrono::steady_clock::now();

        std::vector<SimilarityResult> results;

        if (mode == "sequential") {
            results = compareDocumentsSequential(
                documents,
                threshold
            );
        }
        else {
            results = compareDocumentsParallel(
                documents,
                threshold,
                threadCount
            );
        }

        const auto finish =
            std::chrono::steady_clock::now();

        const double milliseconds =
            std::chrono::duration<double, std::milli>(
                finish - start
            ).count();

        // 6. Проверяем ответ другой реализацией.
        // Этот этап находится вне измеренного времени.
        if (verify) {
            std::vector<SimilarityResult> reference;

            if (mode == "parallel") {
                reference = compareDocumentsSequential(
                    documents,
                    threshold
                );
            }
            else {
                reference = compareDocumentsParallel(
                    documents,
                    threshold,
                    threadCount
                );
            }

            bool equal =
                results.size() == reference.size();

            if (equal) {
                for (
                    std::size_t i = 0;
                    i < results.size();
                    ++i
                ) {
                    const auto& actual = results[i];
                    const auto& expected = reference[i];

                    if (
                        actual.firstFile != expected.firstFile ||
                        actual.secondFile != expected.secondFile ||
                        !std::isfinite(actual.similarity) ||
                        !std::isfinite(expected.similarity) ||
                        std::abs(
                            actual.similarity -
                            expected.similarity
                        ) > 1e-12
                    ) {
                        equal = false;
                        break;
                    }
                }
            }

            if (!equal) {
                std::cerr << "Verification: FAILED\n";
                return 1;
            }

            std::cout << "Verification: PASSED\n";
        }

        // 7. Выводим и сохраняем результаты.
        std::cout
            << "\nMode: " << mode
            << "\nDocuments: " << documents.size()
            << "\nMatching pairs: " << results.size()
            << '\n';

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

        saveResultsCsv(results, outputPath);

        std::cout
            << std::setprecision(3)
            << "Comparison time (ms): "
            << milliseconds
            << '\n'
            << "Results saved: "
            << outputPath
            << '\n';

        Logger::info(
            "Program finished successfully"
        );

        return 0;
    }
    catch (const std::exception& error) {
        std::cerr
            << "ERROR: "
            << error.what()
            << '\n';

        return 1;
    }
}