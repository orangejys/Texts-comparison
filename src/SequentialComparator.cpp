#include "SequentialComparator.h"
#include "Logger.h"
#include "Similarity.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <stdexcept>

std::vector<SimilarityResult> compareDocumentsSequential(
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

    Logger::info(
        "Sequential comparison started: threshold=" +
        std::to_string(threshold)
    );

    std::vector<SimilarityResult> results;
    std::size_t comparisons = 0;

    for (
        std::size_t i = 0;
        i < documents.size();
        ++i
    ) {
        for (
            std::size_t j = i + 1;
            j < documents.size();
            ++j
        ) {
            const double similarity =
                calculateSimilarity(
                    documents[i].shingles,
                    documents[j].shingles
                );

            ++comparisons;

            if (similarity >= threshold) {
                results.push_back({
                    documents[i].filename,
                    documents[j].filename,
                    similarity
                });
            }
        }
    }

    Logger::info(
        "Sequential comparison finished: comparisons=" +
        std::to_string(comparisons) +
        ", matches=" + std::to_string(results.size())
    );

    return results;
}

namespace {
    std::string quoteCsv(const std::string& value)
    {
        std::string quoted = "\"";

        for (char symbol : value) {
            if (symbol == '"') {
                quoted += '"';
            }

            quoted += symbol;
        }

        return quoted + '"';
    }
}

void saveResultsCsv(
    const std::vector<SimilarityResult>& results,
    const std::string& path
)
{
    std::ofstream file(
        std::filesystem::path(path),
        std::ios::binary
    );

    if (!file) {
        throw std::runtime_error(
            "Cannot create CSV: " + path
        );
    }

    file.imbue(std::locale::classic());

    file << "first_file,second_file,similarity\n";
    file << std::fixed << std::setprecision(6);

    for (const auto& result : results) {
        file
            << quoteCsv(result.firstFile) << ','
            << quoteCsv(result.secondFile) << ','
            << result.similarity << '\n';
    }

    file.close();

    if (!file) {
        throw std::runtime_error(
            "Cannot write CSV: " + path
        );
    }

    Logger::info("Results saved: " + path);
}