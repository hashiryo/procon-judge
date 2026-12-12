#pragma once
// 愚直解 (pj testdata crosscheck 用)。各配布で x から y への道を BFS で見つけ、道の上の頂点の
// 個数を 1 ずつ足す。小さい入力だけを想定する。
#include "pj.hpp"

struct Solver {
  int n;
  vector<pair<int, int>> edges;
  explicit Solver(int n_, const vector<pair<int, int>> &edges_) : n(n_), edges(edges_) {}

  vector<int> run(const vector<array<int, 3>> &qs) {
    int maxz = 1;
    for (auto &e : qs) maxz = max(maxz, e[2]);
    vector<vector<int>> g(n);
    for (auto &[a, b] : edges) g[a].push_back(b), g[b].push_back(a);
    vector<vector<long long>> cnt(n, vector<long long>(maxz + 1, 0));
    vector<int> p(n), que(n);
    for (auto &[x, y, z] : qs) {
      fill(p.begin(), p.end(), -2);
      int qh = 0, qt = 0;
      que[qt++] = x, p[x] = -1;
      while (qh < qt) {
        const int v = que[qh++];
        if (v == y) break;
        for (int u : g[v])
          if (p[u] == -2) p[u] = v, que[qt++] = u;
      }
      for (int v = y; v >= 0; v = p[v]) ++cnt[v][z];
    }
    vector<int> ans(n, 0);
    for (int v = 0; v < n; ++v) {
      int best = 0;
      long long bc = 0;
      for (int c = 1; c <= maxz; ++c)
        if (cnt[v][c] > bc) bc = cnt[v][c], best = c;
      ans[v] = best;
    }
    return ans;
  }
};
