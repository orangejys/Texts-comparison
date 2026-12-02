#include "FileReader.h"
#include <exception>
#include <stdexcept>
#include <fstream>
#include <iostream>
#include <string>

int main()
{
    const std::string expected = "Hello, threads!\nSecond line.";

    {
        std::ofstream file("reader_sample.txt", std::ios::binary);
        file << expected;
        file.close();

        if (!file) {
            std::cerr << "FAIL: cannot create test file\n";
            return 1;
        }
    }

    try {
        const std::string actual = readTextFromFile("reader_sample.txt");

        if (actual != expected) {
            std::cerr << "FAIL: file contents do not match\n";
            return 1;
        }

        std::cout << "PASS: file was read correctly\n";
    }
    catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
    

    {
        std::ofstream file("reader_empty.txt", std::ios::binary);
        file.close();

        if (!file){
            std::cerr << "FAIL: cannot create empty test file\n";
            return 1;
        }   
    }

    try {
        const std::string actual = readTextFromFile("reader_empty.txt");

        if (!actual.empty()) { 
            std::cerr <<  "FAIL: expected an empty string\n";
            return 1;
        }

        std::cout << "PASS: empty file was read correctly\n";              
    }

    catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }

    try {
        readTextFromFile("reader_missing.txt");

        std::cerr << "FAIL: expected an exception\n";
        return 1;

    } 
    catch (const std::runtime_error&){
        std::cout << "PASS: missing file caused an exception\n";
    }
    catch (...){
        std::cerr << "FAIL: unexpected exception type\n";
        return 1;
    }

    return 0;
}