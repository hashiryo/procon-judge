#pragma once
// NeoLibrary の range_inversions (neo/algo/count/sequence/range_inversions.hpp) を呼ぶ。クエリを全部先に読む。
#include <utility>
#include <vector>
#include "neo/algo/count/sequence/range_inversions.hpp"
inline std::vector<long long> run(const std::vector<int> &a, const std::vector<std::pair<int, int>> &qs) {
  return range_inversions(a, qs);
}
