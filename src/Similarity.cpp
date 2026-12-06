#include "Similarity.h"

#include <cstddef>

double calculateSimilarity(
    const std::set<std::string>& first,
    const std::set<std::string>& second
)
{

    if (first.empty() || second.empty()) {
        return 0.0;
    }

    std::size_t intersection = 0;

    auto left = first.begin();
    auto right = second.begin();

    while (
        left != first.end() &&
        right != second.end()
    ) {
        if (*left == *right) {
            ++intersection;
            ++left;
            ++right;
        }
        else if (*left < *right) {
            ++left;
        }
        else {
            ++right;
        }
    }

    const auto unionSize =
        first.size() + (second.size() - intersection);

    return
        static_cast<double>(intersection) /
        static_cast<double>(unionSize);
}