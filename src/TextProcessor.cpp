#include "TextProcessor.h"

#include <stdexcept>

std::vector<std::string> SplitIntoWords(
    const std::string& text
)
{
    std::vector<std::string> words;
    std::string word;

    std::size_t start = 0;

    // Пропускаем UTF-8 BOM, если редактор добавил его в начало.
    if (text.compare(0, 3, "\xEF\xBB\xBF") == 0) {
        start = 3;
    }

    for (std::size_t i = start; i < text.size(); ++i) {
        char symbol = text[i];

        if (static_cast<unsigned char>(symbol) >= 128) {
            throw std::invalid_argument(
                "Only ASCII text is supported "
                "(English letters and digits). "
                "Cyrillic and other Unicode text "
                "require a separate tokenizer."
            );
        }

        if (symbol >= 'A' && symbol <= 'Z') {
            symbol = static_cast<char>(
                symbol - 'A' + 'a'
            );
        }

        const bool isLetter =
            symbol >= 'a' && symbol <= 'z';

        const bool isDigit =
            symbol >= '0' && symbol <= '9';

        if (isLetter || isDigit) {
            word += symbol;
        }
        else if (!word.empty()) {
            words.push_back(word);
            word.clear();
        }
    }

    if (!word.empty()) {
        words.push_back(word);
    }

    return words;
}

std::set<std::string> buildShingles(
    const std::vector<std::string>& words,
    int shingleSize
)
{
    if (shingleSize <= 0) {
        throw std::invalid_argument(
            "Shingle size must be positive"
        );
    }

    const auto size =
        static_cast<std::size_t>(shingleSize);

    std::set<std::string> shingles;

    if (words.size() < size) {
        return shingles;
    }

    for (
        std::size_t i = 0;
        i <= words.size() - size;
        ++i
    ) {
        std::string shingle;

        for (std::size_t j = 0; j < size; ++j) {
            if (j != 0) {
                shingle += ' ';
            }

            shingle += words[i + j];
        }

        shingles.insert(shingle);
    }

    return shingles;
}