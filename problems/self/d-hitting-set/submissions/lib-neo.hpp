#pragma once
#include <optional>
#include <vector>
#include "neo/algo/optimize/cover/bounded_hitting_set.hpp"

// NeoLibrary の bounded_hitting_set をそのまま呼ぶ。
inline std::optional<std::vector<int>> solve(int n, const std::vector<std::vector<int>> &sets, int k) {
  return bounded_hitting_set(n, sets, k);
}
