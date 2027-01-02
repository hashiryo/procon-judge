#pragma once
// NeoLibrary の max_independent_set_sparse (neo/algo/optimize/clique/sparse_independent_set.hpp)。
#include <array>
#include <vector>
#include "neo/algo/optimize/clique/sparse_independent_set.hpp"
inline std::vector<int> solve(int n, const std::vector<std::array<int, 2>> &es) {
  return max_independent_set_sparse(n, es);
}
