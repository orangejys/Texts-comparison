#pragma once

#include "Document.h"
#include "SequentialComparator.h"

#include <cstddef>
#include <utility>
#include <vector>

using DocumentPair = std::pair<std::size_t, std::size_t>;

std::vector<DocumentPair> buildComparisonPairs(
    std::size_t documentCount
);

std::vector<SimilarityResult> compareRange(
    const std::vector<Document>& documents,
    const std::vector<DocumentPair>& pairs,
    std::size_t begin,
    std::size_t end,
    double threshold
);

std::vector<SimilarityResult> compareDocumentsParallel(
    const std::vector<Document>& documents,
    double threshold,
    int threadCount
);