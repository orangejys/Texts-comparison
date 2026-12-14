#include "Logger.h"
#include "ParallelComparator.h"
#include "SequentialComparator.h"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

// Если проверка не прошла — сообщаем об ошибке.
void check(bool condition, const std::string& message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

// Сравниваем результаты двух реализаций.
void checkSame(
    const std::vector<SimilarityResult>& expected,
    const std::vector<SimilarityResult>& actual
)
{
    check(
        actual.size() == expected.size(),
        "Different result counts"
    );

    for (std::size_t i = 0; i < expected.size(); ++i) {
        check(
            actual[i].firstFile == expected[i].firstFile &&
            actual[i].secondFile == expected[i].secondFile,
            "Different pairs or pair order"
        );

        check(
            std::isfinite(actual[i].similarity) &&
            std::isfinite(expected[i].similarity) &&
            std::abs(
                actual[i].similarity - expected[i].similarity
            ) <= 1e-12,
            "Different similarity values"
        );
    }
}

// Проверяем один набор документов с разным числом потоков.
void testCase(
    const std::string& name,
    const std::vector<Document>& documents,
    double threshold,
    std::size_t expectedCount
)
{
    const auto sequential = compareDocumentsSequential(
        documents,
        threshold
    );

    check(
        sequential.size() == expectedCount,
        name + ": wrong expected count"
    );

    for (int threads : {1, 2, 3, 4, 32}) {
        const auto parallel = compareDocumentsParallel(
            documents,
            threshold,
            threads
        );

        checkSame(sequential, parallel);
    }

    std::cout << "PASS: " << name << '\n';
}

int main()
{
    try {
        Logger::setQuiet(true);

        // Используем готовые шинглы:
        // проверяем именно этап сравнения документов.
        const std::vector<Document> documents = {
            {"A", {"a", "b", "c"}},
            {"B", {"a", "b", "c", "d", "e", "f"}},
            {"C", {"x"}},
            {"D", {"a", "b", "c"}},
            {"E", {}}
        };

        // 1. Нет документов — нет результатов.
        testCase(
            "empty input",
            {},
            0.5,
            0
        );

        // 2. Один документ нельзя сравнивать с самим собой.
        testCase(
            "one document",
            {{"A", {"a"}}},
            0.5,
            0
        );

        // 3. Одна пара при запросе большого числа потоков.
        testCase(
            "one pair",
            {
                {"A", {"a"}},
                {"B", {"a"}}
            },
            1.0,
            1
        );

        // 4. Пять документов дают десять уникальных пар.
        // При пороге 0 должны вернуться абсолютно все пары.
        testCase(
            "all 10 pairs",
            documents,
            0.0,
            10
        );

        // 5. При пороге 0.5 подходят:
        // A-B: 0.5
        // A-D: 1.0
        // B-D: 0.5
        testCase(
            "threshold 0.5",
            documents,
            0.5,
            3
        );

        // 6. При пороге 1 подходит только A-D.
        testCase(
            "exact duplicates only",
            documents,
            1.0,
            1
        );

        // 7. Повторные запуски должны давать один ответ.
        const auto expected = compareDocumentsSequential(
            documents,
            0.5
        );

        for (int repeat = 0; repeat < 20; ++repeat) {
            const auto actual = compareDocumentsParallel(
                documents,
                0.5,
                4
            );

            checkSame(expected, actual);
        }

        std::cout << "PASS: 20 repeated runs\n";

        // 8. Нельзя запускать ноль или отрицательное число потоков.
        for (int threads : {0, -1}) {
            bool caught = false;

            try {
                compareDocumentsParallel(
                    documents,
                    0.5,
                    threads
                );
            }
            catch (const std::invalid_argument&) {
                caught = true;
            }

            check(
                caught,
                "Invalid thread count was accepted"
            );
        }

        std::cout << "PASS: invalid thread counts rejected\n";
        std::cout << "ALL TESTS PASSED\n";

        return 0;
    }
    catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}