#pragma once
#include <array>
#include <vector>
#include "neo/algo/optimize/path/longest_path.hpp"

// NeoLibrary の longest_path で、最長の単純道の頂点の数を返す。
inline int solve(int n, const std::vector<std::array<int, 2>> &es) {
  return longest_path(n, es);
}
