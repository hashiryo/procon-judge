#pragma once
#include <array>
#include <optional>
#include <vector>
#include "neo/algo/optimize/cover/bounded_vertex_cover.hpp"

// NeoLibrary の bounded_vertex_cover をそのまま呼ぶ。
inline std::optional<std::vector<int>> solve(int n, const std::vector<std::array<int, 2>> &es, int k) {
  return bounded_vertex_cover(n, es, k);
}
