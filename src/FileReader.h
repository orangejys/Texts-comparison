#pragma once

#include "Document.h"

#include <string>
#include <vector>

std::string readTextFromFile(
    const std::string& path
);

std::vector<Document> loadDocuments(
    const std::string& folder,
    int shingleSize
);