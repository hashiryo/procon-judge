#pragma once
#include <array>
#include <vector>
#include "_shared/old-neo/weighted_clique.hpp"

// 比べる相手。NeoLibrary の 2027-01-02 までの max_weight_clique (_shared/old-neo/weighted_clique.hpp に写し) を使う。
// 列の並びは探索で選んだ順 (番号の昇順ではない)。
inline std::vector<int> solve(int n, const std::vector<std::array<int, 2>> &es, const std::vector<long long> &w) {
  return old_neo::max_weight_clique(n, es, w);
}
