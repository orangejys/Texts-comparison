#include "ParallelComparator.h"
#include "Similarity.h"
#include "Logger.h"



#include <cmath>
#include <algorithm>
#include <stdexcept>
#include <exception>
#include <thread>





std::vector<DocumentPair> buildComparisonPairs(
    std::size_t documentCount
)
{
    std::vector<DocumentPair> pairs;

    for (std::size_t i = 0; i < documentCount; ++i) {
        for (std::size_t j = i + 1; j < documentCount; ++j) {
            pairs.push_back({i, j});
        }
    }

    return pairs;
}

std::vector<SimilarityResult> compareRange(
    const std::vector<Document>& documents,
    const std::vector<DocumentPair>& pairs,
    std::size_t begin,
    std::size_t end,
    double threshold
)
{
    if (begin > end || end > pairs.size()) {
        throw std::out_of_range(
            "Invalid comparison range"
        );
    }

    if (
        !std::isfinite(threshold) ||
        threshold < 0.0 ||
        threshold > 1.0
    ) {
        throw std::invalid_argument(
            "Threshold must be between 0 and 1"
        );
    }

    std::vector<SimilarityResult> results;

    for (std::size_t k = begin; k < end; ++k) {
        const auto& pair = pairs[k];

        const auto& first = documents[pair.first];
        const auto& second = documents[pair.second];

        const double similarity = calculateSimilarity(
            first.shingles,
            second.shingles
        );

        if (similarity >= threshold) {
            results.push_back({
                first.filename,
                second.filename,
                similarity
            });
        }
    }

    return results;
}

std::vector<SimilarityResult> compareDocumentsParallel(
    const std::vector<Document>& documents,
    double threshold,
    int threadCount
)
{
    if (threadCount <= 0) {
        throw std::invalid_argument(
            "Thread count must be positive"
        );
    }

    if (
        !std::isfinite(threshold) ||
        threshold < 0.0 ||
        threshold > 1.0
    ) {
        throw std::invalid_argument(
            "Threshold must be between 0 and 1"
        );
    }

    const auto pairs = buildComparisonPairs(documents.size());

    if (pairs.empty()) {
        return {};
    }

    // Не запускаем больше потоков, чем имеется заданий.
    const std::size_t workerCount = std::min(
        static_cast<std::size_t>(threadCount),
        pairs.size()
    );

    std::vector<std::vector<SimilarityResult>> threadResults(
        workerCount
    );

    std::vector<std::exception_ptr> errors(workerCount);

    std::vector<std::thread> threads;
    threads.reserve(workerCount);

    const std::size_t baseSize =
        pairs.size() / workerCount;

    const std::size_t remainder =
        pairs.size() % workerCount;

    std::size_t begin = 0;

    Logger::info(
        "Parallel comparison started: requested threads=" +
        std::to_string(threadCount) +
        ", workers=" + std::to_string(workerCount)
    );

    try {
        for (
            std::size_t worker = 0;
            worker < workerCount;
            ++worker
        ) {
            const std::size_t taskCount =
                baseSize + (worker < remainder ? 1 : 0);

            const std::size_t end = begin + taskCount;

            threads.emplace_back(
                [&, worker, begin, end]() {
                    try {
                        Logger::info(
                            "Worker " +
                            std::to_string(worker + 1) +
                            " started: range=[" +
                            std::to_string(begin) + ", " +
                            std::to_string(end) + ")"
                        );

                        threadResults[worker] = compareRange(
                            documents,
                            pairs,
                            begin,
                            end,
                            threshold
                        );

                        Logger::info(
                            "Worker " +
                            std::to_string(worker + 1) +
                            " finished: comparisons=" +
                            std::to_string(end - begin) +
                            ", matches=" +
                            std::to_string(
                                threadResults[worker].size()
                            )
                        );
                    }
                    catch (...) {
                        errors[worker] =
                            std::current_exception();
                    }
                }
            );

            begin = end;
        }
    }
    catch (...) {
        // Если запуск очередного потока не удался,
        // ждём все уже запущенные потоки.
        for (auto& thread : threads) {
            if (thread.joinable()) {
                thread.join();
            }
        }

        throw;
    }

    for (auto& thread : threads) {
        thread.join();
    }

    // Ошибки читаем только после завершения потоков.
    for (const auto& error : errors) {
        if (error) {
            std::rethrow_exception(error);
        }
    }

    std::vector<SimilarityResult> results;

    for (const auto& part : threadResults) {
        results.insert(
            results.end(),
            part.begin(),
            part.end()
        );
    }

    Logger::info(
        "Parallel comparison finished: comparisons=" +
        std::to_string(pairs.size()) +
        ", matches=" +
        std::to_string(results.size())
    );

    return results;
}