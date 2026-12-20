#pragma once
#include <array>
#include <optional>
#include <vector>
#include "neo/algo/optimize/cover/bounded_feedback_vertex_set.hpp"

// NeoLibrary の bounded_feedback_vertex_set をそのまま呼ぶ。
inline std::optional<std::vector<int>> solve(int n, const std::vector<std::array<int, 2>> &es, int k) {
  return bounded_feedback_vertex_set(n, es, k);
}
