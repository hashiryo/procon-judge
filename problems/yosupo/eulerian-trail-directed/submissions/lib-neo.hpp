#pragma once
// 有向グラフのオイラー路を、NeoLibrary の euler_trail_directed で解く。
#include <array>
#include <optional>
#include <utility>
#include <vector>
#include "neo/algo/decide/graph/euler_trail.hpp"

struct Solver {
  int n;
  std::vector<std::array<int, 2>> es;  // 辺 i は es[i][0] -> es[i][1]
  std::optional<EulerTrail> trail;

  Solver(int n_, std::vector<int> u, std::vector<int> v) : n(n_) {
    es.resize(u.size());
    for (size_t i = 0; i < u.size(); ++i) es[i] = {u[i], v[i]};
  }
  void run() { trail = euler_trail_directed(n, es); }
  bool ok() const { return trail.has_value(); }
  const std::vector<int> &vertex() const { return trail->vertex; }
  const std::vector<int> &edge() const { return trail->edge; }
};
