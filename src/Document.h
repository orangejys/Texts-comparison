#pragma once

#include <set>
#include <string>

struct Document {
    std::string filename;
    std::set<std::string> shingles;
};