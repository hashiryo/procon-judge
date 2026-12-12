#pragma once
// 期待出力を作る参照実装。平方分割で赤い頂点をため、B 回塗るたびに多始点の幅優先で全頂点の一番近い赤までの
// 距離を作り直す。直前の作り直しのあとに塗った頂点は、問いのたびに 1 つずつ距離を出す。距離はオイラーツアーと
// sparse table の LCA で O(1)。再帰しない。B は sqrt(n)。
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>
#include "pj.hpp"

struct Solver {
  int n, block;
  std::vector<std::vector<int>> g;
  std::vector<int> dep, par, first, euler, lg;
  std::vector<std::vector<int>> st;
  std::vector<char> red;
  std::vector<int> best, buf;
  Solver(int n_, const std::vector<std::array<int, 2>>& es)
      : n(n_), block(std::max(1, int(std::sqrt(double(n_))))), g(std::size_t(n_)), dep(std::size_t(n_), 0),
        par(std::size_t(n_), -1), first(std::size_t(n_), 0), red(std::size_t(n_), 0), best(std::size_t(n_), 0) {
    for (const auto& e : es) g[e[0]].push_back(e[1]), g[e[1]].push_back(e[0]);
    if (n <= 0) return;
    // 根 0 から、行きがけのオイラーツアー。頂点を離れるたびに親を 1 つ戻す。
    euler.reserve(2 * std::size_t(n) - 1);
    std::vector<int> it(std::size_t(n), 0), stk;
    stk.reserve(std::size_t(n));
    euler.push_back(0), stk.push_back(0);
    while (!stk.empty()) {
      const int v = stk.back();
      if (it[v] < int(g[v].size())) {
        const int u = g[v][it[v]++];
        if (u == par[v]) continue;
        par[u] = v, dep[u] = dep[v] + 1, first[u] = int(euler.size());
        euler.push_back(u), stk.push_back(u);
      } else {
        stk.pop_back();
        if (!stk.empty()) euler.push_back(stk.back());
      }
    }
    // sparse table。区間で深さが最小の頂点を持つ。
    const int len = int(euler.size());
    lg.assign(std::size_t(len) + 1, 0);
    for (int i = 2; i <= len; ++i) lg[i] = lg[i / 2] + 1;
    st.assign(std::size_t(lg[len]) + 1, {});
    st[0] = euler;
    for (int k = 1; (1 << k) <= len; ++k) {
      const int half = 1 << (k - 1), span = 1 << k;
      st[k].resize(std::size_t(len - span + 1));
      for (int i = 0; i + span <= len; ++i) {
        const int a = st[k - 1][i], b = st[k - 1][i + half];
        st[k][i] = dep[a] < dep[b] ? a : b;
      }
    }
    red[0] = 1;
    rebuild();
  }
  int lca(int u, int v) const {
    int l = first[u], r = first[v];
    if (l > r) std::swap(l, r);
    const int k = lg[r - l + 1];
    const int a = st[k][l], b = st[k][r - (1 << k) + 1];
    return dep[a] < dep[b] ? a : b;
  }
  int dist(int u, int v) const { return dep[u] + dep[v] - 2 * dep[lca(u, v)]; }
  // 赤い頂点ぜんぶから多始点の幅優先。best[v] は一番近い赤までの距離。
  void rebuild() {
    std::fill(best.begin(), best.end(), -1);
    std::vector<int> q;
    q.reserve(std::size_t(n));
    for (int v = 0; v < n; ++v)
      if (red[v]) best[v] = 0, q.push_back(v);
    for (std::size_t i = 0; i < q.size(); ++i) {
      const int v = q[i];
      for (const int u : g[v])
        if (best[u] < 0) best[u] = best[v] + 1, q.push_back(u);
    }
    buf.clear();
  }
  std::vector<int> run(const std::vector<std::array<int, 2>>& ops) {
    std::vector<int> ans;
    ans.reserve(ops.size());
    for (const auto& e : ops) {
      if (e[0] == 0) {
        red[e[1]] = 1, buf.push_back(e[1]);
        if (int(buf.size()) >= block) rebuild();
      } else {
        int res = best[e[1]];
        for (const int u : buf) res = std::min(res, dist(u, e[1]));
        ans.push_back(res);
      }
    }
    return ans;
  }
};
