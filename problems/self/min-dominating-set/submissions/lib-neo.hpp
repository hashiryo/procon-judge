#pragma once
#include "neo/algo/optimize/cover/min_dominating_set.hpp"

// NeoLibrary の minimum_dominating_set をそのまま呼ぶ。
inline std::vector<int> solve(int n, const std::vector<std::pair<int, int>> &edges) {
  return minimum_dominating_set(n, edges);
}
