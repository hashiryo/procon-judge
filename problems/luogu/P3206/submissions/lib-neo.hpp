#pragma once
// NeoLibrary の OfflineDynamicMinimumSpanningForest で解く。重みの変更を「古い版の辺を cut して、
// 新しい版の辺を link する」に直し、通知のたびに query を積んでから solve で答えを受ける。
#include <array>
#include <cstddef>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/graph/OfflineDynamicMinimumSpanningForest.hpp"

struct Solver {
  int n;
  std::vector<int> eu, ev, ew;
  explicit Solver(int n_, const std::vector<std::array<long long, 3>>& es)
      : n(n_), eu(es.size()), ev(es.size()), ew(es.size()) {
    for (std::size_t i = 0; i < es.size(); ++i) eu[i] = int(es[i][0]), ev[i] = int(es[i][1]), ew[i] = int(es[i][2]);
  }
  std::vector<long long> run(const std::vector<std::array<long long, 2>>& ops) {
    OfflineDynamicMinimumSpanningForest<int> f(n);
    for (std::size_t i = 0; i < eu.size(); ++i) f.link(eu[i], ev[i], ew[i]);
    for (const auto& e : ops) {
      const int k = int(e[0]);
      f.cut(eu[k], ev[k]);
      f.link(eu[k], ev[k], int(e[1]));
      f.query();
    }
    return f.solve();
  }
};
