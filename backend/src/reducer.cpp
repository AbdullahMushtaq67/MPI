#include "reducer.h"
#include <sstream>

std::vector<KeyValue> localCombine(const std::vector<KeyValue>& pairs) {
    std::map<std::string, int> combined;
    for (const auto& kv : pairs)
        combined[kv.key] += kv.value;
    std::vector<KeyValue> out;
    for (const auto& kv : combined) {
        KeyValue tmp;
        tmp.key = kv.first;
        tmp.value = kv.second;
        out.push_back(tmp);
    }
    return out;
}

std::string serializePairs(const std::vector<KeyValue>& pairs) {
    std::ostringstream oss;
    for (const auto& kv : pairs)
        oss << kv.key << " " << kv.value << "\n";
    return oss.str();
}

std::vector<KeyValue> deserializePairs(const std::string& data) {
    std::vector<KeyValue> pairs;
    std::istringstream iss(data);
    std::string key;
    int val;
    while (iss >> key >> val) {
        KeyValue kv;
        kv.key = key;
        kv.value = val;
        pairs.push_back(kv);
    }
    return pairs;
}

std::map<std::string, int> reduce(const std::vector<KeyValue>& pairs) {
    std::map<std::string, int> result;
    for (const auto& kv : pairs)
        result[kv.key] += kv.value;
    return result;
}
