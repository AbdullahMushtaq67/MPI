#include "mapper.h"
#include <sstream>
#include <cctype>

// ─── Normalize: lowercase + strip non-alpha ───────────────────────────────
std::string normalize(const std::string& word) {
    std::string out;
    for (char c : word)
        if (std::isalpha((unsigned char)c))
            out += std::tolower((unsigned char)c);
    return out;
}

// ─── MAP: Word Count ──────────────────────────────────────────────────────
std::vector<KeyValue> mapWordCount(const std::string& chunk) {
    std::vector<KeyValue> pairs;
    std::istringstream iss(chunk);
    std::string word;
    while (iss >> word) {
        std::string clean = normalize(word);
        if (!clean.empty())
            pairs.push_back({clean, 1});
    }
    return pairs;
}

// ─── MAP: Log Analysis ────────────────────────────────────────────────────
std::vector<KeyValue> mapLogAnalysis(const std::string& chunk) {
    std::vector<KeyValue> pairs;
    std::istringstream iss(chunk);
    std::string line;
    while (std::getline(iss, line)) {
        if      (line.find("ERROR") != std::string::npos) pairs.push_back({"ERROR", 1});
        else if (line.find("WARN")  != std::string::npos) pairs.push_back({"WARN",  1});
        else if (line.find("INFO")  != std::string::npos) pairs.push_back({"INFO",  1});
    }
    return pairs;
}
