#pragma once
#include <string>

class Logger {
public:
    static void setFilePath(const std::string& path);
    static void info(const std::string& message);
    static void error(const std::string& message);
};