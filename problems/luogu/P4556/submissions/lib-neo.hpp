#pragma once
// NeoLibrary の併合できるセグメント木 (MergeableSegmentTree) を使う提出。頂点ごとに色の個数の木を
// 持ち、配布を x と y に +1、lca と lca の親に -1 と置き、子から親へ併合する。木の値は
// (個数, 色) で、個数が大きい方、同じなら色が小さい方を選ぶ。
#include "neo/base/ds/range/MergeableSegmentTree.hpp"

namespace p4556 {
struct CntColor {
  using T = struct S { int cnt, col; };
  using commute = void;
  static constexpr T ti() { return T{0, 1 << 30}; }
  static constexpr T op(T a, T b) { return a.cnt != b.cnt ? (a.cnt > b.cnt ? a : b) : (a.col < b.col ? a : b); }
  // 同じ色の葉は個数を足す。col は葉の位置で決まる。
  static constexpr T merge_leaf(T a, T b) { return T{a.cnt + b.cnt, a.cnt ? a.col : b.col}; }
};
}  // namespace p4556

struct Solver {
  int n;
  vector<pair<int, int>> edges;
  explicit Solver(int n_, const vector<pair<int, int>> &edges_) : n(n_), edges(edges_) {}

  vector<int> run(const vector<array<int, 3>> &qs) {
    using Seg = MergeableSegmentTree<p4556::CntColor>;
    int maxz = 1;
    for (auto &e : qs) maxz = max(maxz, e[2]);
    vector<vector<int>> g(n);
    for (auto &[a, b] : edges) g[a].push_back(b), g[b].push_back(a);
    // 根 0 の反復 DFS。親、深さ、行きがけの並び。
    vector<int> par(n, -1), dep(n, 0), order;
    order.reserve(n);
    {
      vector<int> it(n, 0), st{0};
      order.push_back(0);
      while (!st.empty()) {
        const int v = st.back();
        if (it[v] < (int)g[v].size()) {
          const int u = g[v][it[v]++];
          if (u == par[v]) continue;
          par[u] = v, dep[u] = dep[v] + 1, order.push_back(u), st.push_back(u);
        } else st.pop_back();
      }
    }
    int LOG = 1;
    while ((1 << LOG) < n) ++LOG;
    vector<vector<int>> up(LOG, vector<int>(n));
    for (int i = 0; i < n; ++i) up[0][i] = par[i] < 0 ? i : par[i];
    for (int k = 1; k < LOG; ++k)
      for (int i = 0; i < n; ++i) up[k][i] = up[k - 1][up[k - 1][i]];
    auto lca = [&](int a, int b) {
      if (dep[a] < dep[b]) swap(a, b);
      for (int d = dep[a] - dep[b], k = 0; d; ++k, d >>= 1)
        if (d & 1) a = up[k][a];
      if (a == b) return a;
      for (int k = LOG - 1; k >= 0; --k)
        if (up[k][a] != up[k][b]) a = up[k][a], b = up[k][b];
      return up[0][a];
    };
    Seg seg(maxz);
    vector<int> root(n, 0);
    auto add = [&](int v, int c, int d) {
      root[v] = seg.mul(root[v], c, p4556::CntColor::T{d, c});
    };
    for (auto &[x, y, z] : qs) {
      const int l = lca(x, y);
      add(x, z - 1, 1), add(y, z - 1, 1), add(l, z - 1, -1);
      if (par[l] >= 0) add(par[l], z - 1, -1);
    }
    // 行きがけの並びの逆から、子の木を親へ併合する。併合すると v の木は親の木に混ざり、
    // 親の根が v の根を指すことがあるので、答えは併合の直前に読む。
    vector<int> ans(n);
    for (int i = n - 1; i >= 1; --i) {
      const int v = order[i];
      auto t = seg.all_prod(root[v]);
      ans[v] = t.cnt > 0 ? t.col + 1 : 0;
      root[par[v]] = seg.merge(root[par[v]], root[v]);
    }
    auto t = seg.all_prod(root[0]);
    ans[0] = t.cnt > 0 ? t.col + 1 : 0;
    return ans;
  }
};
