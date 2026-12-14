#include "DocumentGenerator.h"

#include <filesystem>
#include <fstream>
#include <random>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

void generateDocuments(
    const std::string& folder,
    int documentCount,
    int wordsPerDocument
)
{
    if (documentCount <= 0 || wordsPerDocument <= 0) {
        throw std::invalid_argument(
            "Document count and word count must be positive"
        );
    }

    fs::create_directories(folder);

    // Проверяем все имена до начала записи.
    for (int i = 0; i < documentCount; ++i) {
        const auto path = fs::path(folder) /
            ("generated_" + std::to_string(i + 1) + ".txt");

        if (fs::exists(path)) {
            throw std::runtime_error(
                "Generated file already exists: " +
                path.string()
            );
        }
    }

    std::mt19937 random(42);
    std::string previousText;

    for (int i = 0; i < documentCount; ++i) {
        std::string text;

        if (i % 10 == 1) {
            // Файлы 2, 12, 22... копируют предыдущий.
            text = previousText;
        }
        else {
            for (
                int word = 0;
                word < wordsPerDocument;
                ++word
            ) {
                text += "word";
                text += std::to_string(random() % 1024);

                if (
                    (word + 1) % 20 == 0 ||
                    word + 1 == wordsPerDocument
                ) {
                    text += '\n';
                }
                else {
                    text += ' ';
                }
            }
        }

        const auto path = fs::path(folder) /
            ("generated_" + std::to_string(i + 1) + ".txt");

        std::ofstream file(path, std::ios::binary);
        file << text;
        file.close();

        if (!file) {
            throw std::runtime_error(
                "Cannot write generated file: " +
                path.string()
            );
        }

        previousText = text;
    }
}