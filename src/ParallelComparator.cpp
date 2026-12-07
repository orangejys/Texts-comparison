#include "ParallelComparator.h"
#include "Similarity.h"
#include "Logger.h"



#include <cmath>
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
    double threshold
)
{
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

    const std::size_t middle = pairs.size() / 2;

    std::vector<SimilarityResult> firstPart;
    std::vector<SimilarityResult> secondPart;

    std::exception_ptr firstError;
    std::exception_ptr secondError;

    std::thread firstThread;
    std::thread secondThread;

    Logger::info("Parallel comparison started: 2 threads");

    try {
        firstThread = std::thread([&]() {
            try {
                Logger::info("Worker 1 started");

                firstPart = compareRange(
                    documents,
                    pairs,
                    0,
                    middle,
                    threshold
                );

                Logger::info(
                    "Worker 1 finished: comparisons=" +
                    std::to_string(middle) +
                    ", matches=" +
                    std::to_string(firstPart.size())
                );
            }
            catch (...) {
                firstError = std::current_exception();
            }
        });

        secondThread = std::thread([&]() {
            try {
                Logger::info("Worker 2 started");

                secondPart = compareRange(
                    documents,
                    pairs,
                    middle,
                    pairs.size(),
                    threshold
                );

                Logger::info(
                    "Worker 2 finished: comparisons=" +
                    std::to_string(pairs.size() - middle) +
                    ", matches=" +
                    std::to_string(secondPart.size())
                );
            }
            catch (...) {
                secondError = std::current_exception();
            }
        });
    }
    catch (...) {
        // Если запуск потока не удался,
        // ждём те потоки, которые уже запустились.
        if (firstThread.joinable()) {
            firstThread.join();
        }

        if (secondThread.joinable()) {
            secondThread.join();
        }

        throw;
    }

    firstThread.join();
    secondThread.join();

    if (firstError) {
        std::rethrow_exception(firstError);
    }

    if (secondError) {
        std::rethrow_exception(secondError);
    }

    firstPart.insert(
        firstPart.end(),
        secondPart.begin(),
        secondPart.end()
    );

    Logger::info(
        "Parallel comparison finished: comparisons=" +
        std::to_string(pairs.size()) +
        ", matches=" +
        std::to_string(firstPart.size())
    );

    return firstPart;
}