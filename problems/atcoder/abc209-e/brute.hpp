#pragma once
// 愚直解。勝敗の表が変わらなくなるまで、全部の局面を繰り返し見る (後退解析の決まりをそのまま当てて収束を待つ)。
// 小さい入力 (gen.py の seed 1000 以上) でだけ使う。
#include "common.hpp"

struct Solver {
  ShiritoriGraph g;
  vector<int> ans;

  Solver(const vector<string> &s) : g(build_shiritori_graph(s)) {}

  void run() {
    const int n = g.n;
    vector<vector<int>> out(n);
    for (const auto &e : g.edges) out[e[0]].push_back(e[1]);
    vector<int> r(n, 0);
    for (bool changed = true; changed;) {
      changed = false;
      for (int u = 0; u < n; ++u) {
        if (r[u] != 0) continue;
        bool any_lose = false, all_win = true;
        for (const int v : out[u]) {
          if (r[v] == -1) any_lose = true;
          if (r[v] != 1) all_win = false;
        }
        if (any_lose) r[u] = 1, changed = true;
        else if (all_win) r[u] = -1, changed = true;
      }
    }
    ans.resize(g.suffix.size());
    for (size_t i = 0; i < g.suffix.size(); ++i) ans[i] = -r[g.suffix[i]];
  }

  const vector<int> &answer() const { return ans; }
};
