#pragma once
// NeoLibrary の後退解析 (neo/algo/compute/game/retrograde_analysis.hpp) を使う。
#include "common.hpp"
#include "neo/algo/compute/game/retrograde_analysis.hpp"

struct Solver {
  ShiritoriGraph g;
  RetrogradeResult res;
  Solver(const vector<string> &s) : g(build_shiritori_graph(s)) {}
  void run() { res = retrograde_analysis(g.n, g.edges); }
  vector<int> answer() const {
    vector<int> ans(g.suffix.size());
    for (size_t i = 0; i < g.suffix.size(); ++i) ans[i] = -int(res.result[g.suffix[i]]);
    return ans;
  }
};
