#pragma once
// 参照実装。NeoLibrary の range_inversions を使う (小さな入力は brute.hpp と突き合わせた)。
#include <utility>
#include <vector>
#include "neo/algo/count/sequence/range_inversions.hpp"
inline std::vector<long long> run(const std::vector<int> &a, const std::vector<std::pair<int, int>> &qs) {
  return range_inversions(a, qs);
}
