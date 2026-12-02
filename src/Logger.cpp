#include "Logger.h"
#include <iostream>
#include <mutex>
#include <fstream>

namespace {
    std::mutex logMutex;
}

void Logger::info(const std::string &message)
{
    std::lock_guard<std::mutex> lock(logMutex);

    std::cout << "[INFO] "<< message << '\n';

    std::ofstream file("log.txt", std::ios::app);

    file << "[INFO] " << message << std::endl;

    if (!file) {
        std::cerr << "[LOGGER ERROR] Cannot write to log.txt\n";
    }
    
}

void Logger::error(const std::string &message)
{
    std::lock_guard<std::mutex> lock(logMutex);

    std::cerr << "[ERROR] "<< message << '\n';

    std::ofstream file("log.txt", std::ios::app);

    file << "[ERROR] " << message << std::endl;

    if (!file) {
        std::cerr << "[LOGGER ERROR] Cannot write to log.txt\n";
    }
    
}
