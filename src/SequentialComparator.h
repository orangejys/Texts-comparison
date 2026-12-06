#pragma once

#include "Document.h"

#include <string>
#include <vector>

struct SimilarityResult {
    std::string firstFile;
    std::string secondFile;
    double similarity;
};

std::vector<SimilarityResult> compareDocumentsSequential(
    const std::vector<Document>& documents,
    double threshold
);

void saveResultsCsv(
    const std::vector<SimilarityResult>& results,
    const std::string& path
);