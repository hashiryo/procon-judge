#pragma once
// NeoLibrary の OfflineDynamicMinimumSpanningForest で解く。操作をそのまま link、cut、query に渡し、
// solve で問いの答えを受ける。
#include <array>
#include <cstddef>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/graph/OfflineDynamicMinimumSpanningForest.hpp"

struct Solver {
  int n;
  explicit Solver(int n_) : n(n_) {}
  std::vector<long long> run(const std::vector<std::array<long long, 4>>& ops) {
    OfflineDynamicMinimumSpanningForest<int> f(n);
    for (const auto& e : ops) {
      if (e[0] == 0) f.link(int(e[1]), int(e[2]), int(e[3]));
      else if (e[0] == 1) f.cut(int(e[1]), int(e[2]));
      else f.query();
    }
    return f.solve();
  }
};
