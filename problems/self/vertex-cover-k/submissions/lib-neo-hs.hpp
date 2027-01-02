#pragma once
// NeoLibrary の bounded_hitting_set (neo/algo/optimize/cover/bounded_hitting_set.hpp) を、
// 大きさ 2 の辺 (自己ループは飛ばす) の hitting set として呼ぶ。bounded_vertex_cover と同じ問題で比べる。
#include <array>
#include <optional>
#include <vector>
#include "neo/algo/optimize/cover/bounded_hitting_set.hpp"

inline std::optional<std::vector<int>> solve(int n, const std::vector<std::array<int, 2>> &es, int k) {
  std::vector<std::vector<int>> sets;
  sets.reserve(es.size());
  for (const auto &e : es) {
    if (e[0] == e[1]) continue;  // 頂点被覆の問題では自己ループを無視する
    sets.push_back({e[0], e[1]});
  }
  return bounded_hitting_set(n, sets, k);
}
