#pragma once
#include <array>
#include <vector>
#include "neo/algo/optimize/clique/clique.hpp"

// NeoLibrary の max_independent_set (n と辺の本数で補グラフの最大クリークと branch-and-reduce を選ぶ) で、
// 最大独立集合を 1 つ返す。
inline std::vector<int> solve(int n, const std::vector<std::array<int, 2>> &es) {
  return max_independent_set(n, es);
}
