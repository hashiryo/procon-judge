#pragma once
#include "neo/algo/optimize/cover/min_set_cover.hpp"

// NeoLibrary の minimum_set_cover をそのまま呼ぶ。
inline std::optional<std::vector<int>> solve(int m, const std::vector<std::vector<int>> &sets) {
  return minimum_set_cover(m, sets);
}
