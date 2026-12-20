#pragma once
#include <array>
#include <cstdint>
#include <vector>
#include "neo/algo/optimize/path/k_path.hpp"

// NeoLibrary の k_path で、k 頂点の単純道を探す。種は固定。
inline std::vector<int> solve(int n, const std::vector<std::array<int, 2>> &es, int k) {
  return k_path(n, es, k, 0x0f1e2d3c4b5a6978ull);
}
