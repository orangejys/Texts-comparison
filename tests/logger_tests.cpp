#include "Logger.h"
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

int main()
{
    Logger::info("logger_test_info");
    Logger::error("logger_test_error");

    std::ifstream file("log.txt");

    if (!file) {
        std::cerr << "FAIL: cannot open log.txt\n";
        return 1;
    }

    std::vector<std::string> lines;
    std::string line;

    while (std::getline(file, line)) {
        lines.push_back(line);
    }

    const auto count = lines.size();

    if (file.bad() ||
        count < 2 ||
        lines[count - 2] != "[INFO] logger_test_info" ||
        lines[count - 1] != "[ERROR] logger_test_error") {
        std::cerr << "FAIL: unexpected log contents\n";
        return 1;
    }

    std::cout << "PASS: both messages were saved correctly\n";
    return 0;
}