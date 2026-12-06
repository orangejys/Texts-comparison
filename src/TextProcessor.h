#pragma once

#include <set>
#include <string>
#include <vector>

std::vector<std::string> SplitIntoWords(
    const std::string& text
);

std::set<std::string> buildShingles(
    const std::vector<std::string>& words,
    int shingleSize
);