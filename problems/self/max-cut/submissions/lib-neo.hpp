#pragma once
#include <array>
#include <vector>
#include "neo/algo/optimize/cut/max_cut.hpp"

// NeoLibrary の max_cut で、最大カットの辺の数を返す。
inline int solve(int n, const std::vector<std::array<int, 2>> &es) {
  return max_cut(n, es);
}
