#pragma once
// 後退解析の詰めた形 (problems/_shared/retro/compact_queue.hpp) を使う。
#include "common.hpp"
#include "_shared/retro/compact_queue.hpp"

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
