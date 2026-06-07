#pragma once
#include <string>
#include <vector>

struct KeyValue {
    std::string key;
    int         value;
};

// Normalize a word: lowercase, strip non-alpha
std::string normalize(const std::string& word);

// MAP: Word Count — emits (word, 1) for each token
std::vector<KeyValue> mapWordCount(const std::string& chunk);

// MAP: Log Analysis — emits (ERROR/WARN/INFO, 1) per line
std::vector<KeyValue> mapLogAnalysis(const std::string& chunk);
