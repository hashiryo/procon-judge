#pragma once
#include <array>
#include <vector>
#include "neo/algo/optimize/clique/weighted_clique.hpp"

// NeoLibrary の max_weight_clique で、重みの和が最大のクリークの頂点の列を返す。
// 列の並びは探索で選んだ順 (番号の昇順ではない)。
inline std::vector<int> solve(int n, const std::vector<std::array<int, 2>> &es, const std::vector<long long> &w) {
  return max_weight_clique(n, es, w);
}
