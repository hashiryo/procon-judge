#pragma once
#include <array>
#include <vector>
#include "neo/algo/optimize/clique/sparse_independent_set.hpp"

// NeoLibrary の max_independent_set_sparse で、最大独立集合を 1 つ返す。
inline std::vector<int> solve(int n, const std::vector<std::array<int, 2>> &es) {
  return max_independent_set_sparse(n, es);
}
