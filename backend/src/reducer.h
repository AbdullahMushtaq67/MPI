#pragma once
#include "mapper.h"
#include <map>
#include <string>
#include <vector>

// Local combiner: mini-reduce within a single worker's output
// Reduces (word,1),(word,1)... → (word, N) before sending to master
std::vector<KeyValue> localCombine(const std::vector<KeyValue>& pairs);

// Serialize KeyValue pairs to a string for MPI transmission
std::string serializePairs(const std::vector<KeyValue>& pairs);

// Deserialize string back to KeyValue pairs after MPI receive
std::vector<KeyValue> deserializePairs(const std::string& data);

// REDUCE: aggregate all pairs by key → final word counts
std::map<std::string, int> reduce(const std::vector<KeyValue>& pairs);
