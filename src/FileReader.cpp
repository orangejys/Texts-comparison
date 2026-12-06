#include "FileReader.h"
#include "Logger.h"
#include "TextProcessor.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <utility>

namespace fs = std::filesystem;

std::string readTextFromFile(
    const std::string& path
)
{
    Logger::info("Reading file: " + path);

    std::ifstream file(
        fs::path(path),
        std::ios::binary
    );

    if (!file.is_open()) {
        Logger::error("Cannot open file: " + path);

        throw std::runtime_error(
            "Cannot open file: " + path
        );
    }

    std::string text;
    char symbol;

    while (file.get(symbol)) {
        text += symbol;
    }

    if (file.bad()) {
        Logger::error("Cannot read file: " + path);

        throw std::runtime_error(
            "Cannot read file: " + path
        );
    }

    Logger::info(
        "File loaded: " + path +
        ", bytes=" + std::to_string(text.size())
    );

    return text;
}

std::vector<Document> loadDocuments(
    const std::string& folder,
    int shingleSize
)
{
    if (shingleSize <= 0) {
        throw std::invalid_argument(
            "Shingle size must be positive"
        );
    }

    if (!fs::is_directory(fs::path(folder))) {
        throw std::runtime_error(
            "Input folder does not exist "
            "or is not a directory: " + folder
        );
    }

    std::vector<fs::path> paths;

    for (
        const auto& entry :
        fs::directory_iterator(fs::path(folder))
    ) {
        if (!entry.is_regular_file()) {
            continue;
        }

        const auto extension =
            entry.path().extension().string();

        if (
            extension == ".txt" ||
            extension == ".TXT"
        ) {
            paths.push_back(entry.path());
        }
    }

    std::sort(paths.begin(), paths.end());

    std::vector<Document> documents;

    for (const auto& path : paths) {
        const auto text =
            readTextFromFile(path.string());

        std::vector<std::string> words;

        try {
            words = SplitIntoWords(text);
        }
        catch (const std::invalid_argument& error) {
            throw std::runtime_error(
                path.string() + ": " + error.what()
            );
        }

        Document document;

        document.filename =
            path.filename().string();

        document.shingles =
            buildShingles(words, shingleSize);

        Logger::info(
            "Prepared " + document.filename +
            ": words=" + std::to_string(words.size()) +
            ", shingles=" +
            std::to_string(document.shingles.size())
        );

        if (document.shingles.empty()) {
            Logger::info(
                "No shingles in " + document.filename +
                "; its similarity with every "
                "document is defined as 0"
            );
        }

        documents.push_back(std::move(document));
    }

    Logger::info(
        "Documents loaded: " +
        std::to_string(documents.size())
    );

    return documents;
}