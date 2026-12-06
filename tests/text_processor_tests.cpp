"Hello, WORLD!"  → {"hello", "world"}
"one,,,  two"    → {"one", "two"}
"LastWord"      → {"lastword"}
"word "         → {"word"}
""              → {}
"!!! \n\t"      → {}
"Python3 123"   → {"python3", "123"}
"one one"       → {"one", "one"}

const std::vector<std::string> expected = {"hello", "world"};

if (SplitIntoWords("Hello, WORLD!") != expected) {
    std::cerr << "FAIL: text normalization\n";
    return 1;
}