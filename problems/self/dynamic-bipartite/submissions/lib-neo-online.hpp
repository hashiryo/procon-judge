#pragma once
// NeoLibrary の RandomizedOnlineDynamicBipartiteness で解く。オフライン版の lib-neo と同じ操作の列を
// そのまま順に渡し、問い (種類 2) はその場で bipartite() で答える。オフライン版と違い、操作を先に
// 全部積まずに 1 つずつ処理する。
#include <array>
#include <cstddef>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/graph/RandomizedOnlineDynamicBipartiteness.hpp"

struct Solver {
  int n;
  explicit Solver(int n_) : n(n_) {}
  std::vector<char> run(const std::vector<std::array<long long, 3>>& ops) {
    RandomizedOnlineDynamicBipartiteness f(n);
    std::vector<char> ans;
    for (const auto& e : ops) {
      if (e[0] == 0) f.link(int(e[1]), int(e[2]));
      else if (e[0] == 1) f.cut(int(e[1]), int(e[2]));
      else ans.push_back(f.bipartite() ? 1 : 0);
    }
    return ans;
  }
};
