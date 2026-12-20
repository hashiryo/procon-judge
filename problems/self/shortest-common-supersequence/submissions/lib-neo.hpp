#pragma once
#include <string>
#include <vector>
#include "neo/algo/optimize/sequence/shortest_common_supersequence.hpp"

// NeoLibrary の shortest_common_supersequence で、最短共通超系列の長さを返す。
inline int solve(const std::vector<std::string> &ss) {
  return shortest_common_supersequence(ss);
}
