#include "FileReader.h"
#include "Logger.h"
#include <fstream>
#include <stdexcept>

std::string readTextFromFile(const std::string& path)
{
    Logger::info("Reading file: " + path);

    std::ifstream file(path, std::ios::binary);

    if (!file.is_open()) {
        Logger::error("Cannot open file: " + path);
        throw std::runtime_error("Cannot open file: " + path);
    }

    std::string text;
    char symbol;

    while (file.get(symbol)){
        text += symbol;
    }

    if (file.bad()) {
        Logger::error("Cannot read file: " + path);
        throw std::runtime_error("Cannot read file: " + path);
    }

    Logger::info("File loaded: " + path);
    return text;
}