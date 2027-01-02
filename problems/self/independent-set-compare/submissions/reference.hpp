#pragma once
// 参照実装。NeoLibrary の max_independent_set_sparse を使う (小さな入力は brute.hpp と突き合わせた)。
#include <array>
#include <vector>
#include "neo/algo/optimize/clique/sparse_independent_set.hpp"
inline std::vector<int> solve(int n, const std::vector<std::array<int, 2>> &es) {
  return max_independent_set_sparse(n, es);
}
