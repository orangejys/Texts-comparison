#include "Logger.h"

#include <atomic>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>
#include <stdexcept>

namespace {
    std::mutex logMutex;
    std::string logFilePath = "log.txt";

    std::atomic<bool> quietMode{false};

    void writeLog(
        const std::string& level,
        const std::string& message,
        std::ostream& console
    )
    {
        std::lock_guard<std::mutex> lock(logMutex);

        const auto now = std::time(nullptr);
        const auto* local = std::localtime(&now);

        std::ostringstream line;

        if (local != nullptr) {
            line
                << '['
                << std::put_time(local, "%Y-%m-%d %H:%M:%S")
                << "] ";
        }

        line << '[' << level << "] " << message;

        std::ofstream file(logFilePath, std::ios::app);
        file << line.str() << std::endl;

        if (!file) {
            throw std::runtime_error(
                "Cannot write to log: " + logFilePath
            );
        }

        console << line.str() << std::endl;
    }
}

void Logger::setFilePath(const std::string& path)
{
    std::lock_guard<std::mutex> lock(logMutex);

    if (path.empty()) {
        throw std::invalid_argument(
            "Log path must not be empty"
        );
    }

    std::ofstream file(path, std::ios::app);
    file.close();

    if (!file) {
        throw std::runtime_error(
            "Cannot open log: " + path
        );
    }

    logFilePath = path;
}

void Logger::setQuiet(bool value) noexcept
{
    quietMode.store(value);
}

void Logger::info(const std::string& message)
{
    if (quietMode.load()) {
        return;
    }

    writeLog("INFO", message, std::cout);
}

void Logger::error(const std::string& message)
{
    writeLog("ERROR", message, std::cerr);
}