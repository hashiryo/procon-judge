#pragma once
#include "neo/algo/optimize/cover/exact_cover.hpp"

// NeoLibrary の exact_cover で、見つけた被覆を数える。out は void を返すので、全部を列挙する。
inline long long solve(int primary, int secondary, const std::vector<std::vector<int>> &rows) {
  long long cnt = 0;
  exact_cover(primary, secondary, rows, [&](const std::vector<int> &) { ++cnt; });
  return cnt;
}
