#include "FileReader.h"
#include "Logger.h"
#include <exception>
#include <iostream>

int main()
{
    try {
        Logger::info("Program has started");

        const std::string text =
            readTextFromFile("data/text1.txt");

        std::cout << "Document contents:\n" << text;
    }
    catch (const std::exception& error) {
        std::cerr << "Program failed: " << error.what() << '\n';
        return 1;
    }

    return 0;
}