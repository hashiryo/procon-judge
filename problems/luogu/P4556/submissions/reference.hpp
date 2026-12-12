#pragma once
// 参照実装 (ライブラリを使わない)。各部分木の色の個数の和を DSU on tree で取り、色の番号の
// セグメント木で一番多い色 (同じ数なら番号の小さい色) を引く。配布を x と y に +1、lca と lca の
// 親に -1 と置くと、頂点の個数は部分木の和になる。和は負の途中値を経るので、セグメント木は
// 符号つきの値を持つ。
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
    // 根 0 の反復 DFS。par (根は -1)、深さ、行きがけの並び、部分木の範囲、大きい子。
    vector<int> par(n, -1), dep(n, 0), tin(n), tout(n), euler(n), sz(n, 1), heavy(n, -1);
    {
      vector<int> it(n, 0), st{0};
      euler[0] = 0, tin[0] = 0;
      int cnt = 1;
      while (!st.empty()) {
        const int v = st.back();
        if (it[v] < (int)g[v].size()) {
          const int u = g[v][it[v]++];
          if (u == par[v]) continue;
          par[u] = v, dep[u] = dep[v] + 1, tin[u] = cnt, euler[cnt++] = u, st.push_back(u);
        } else {
          tout[v] = cnt, st.pop_back();
          if (par[v] >= 0) {
            sz[par[v]] += sz[v];
            if (heavy[par[v]] < 0 || sz[v] > sz[heavy[par[v]]]) heavy[par[v]] = v;
          }
        }
      }
    }
    // lca (2 つ上への表)。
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
    // 差分配列。
    vector<vector<pair<int, int>>> delta(n);
    for (auto &[x, y, z] : qs) {
      const int l = lca(x, y);
      delta[x].push_back({z - 1, 1}), delta[y].push_back({z - 1, 1}), delta[l].push_back({z - 1, -1});
      if (par[l] >= 0) delta[par[l]].push_back({z - 1, -1});
    }
    // 色の番号のセグメント木。値 (個数, 色) を持ち、個数が大きい方、同じなら色が小さい方。
    int SZ = 1;
    while (SZ < maxz) SZ <<= 1;
    using P = pair<long long, int>;
    vector<P> seg(2 * SZ, P{0, 1 << 30});
    for (int i = 0; i < maxz; ++i) seg[SZ + i].second = i;
    auto better = [](const P &a, const P &b) {
      if (a.first != b.first) return a.first > b.first ? a : b;
      return a.second < b.second ? a : b;
    };
    for (int k = SZ - 1; k >= 1; --k) seg[k] = better(seg[k << 1], seg[k << 1 | 1]);
    auto update = [&](int c, int d) {
      int k = SZ + c;
      seg[k].first += d;
      for (k >>= 1; k; k >>= 1) seg[k] = better(seg[k << 1], seg[k << 1 | 1]);
    };
    auto add_vertex = [&](int v) {
      for (auto [c, d] : delta[v]) update(c, d);
    };
    auto add_subtree = [&](int v) {
      for (int i = tin[v]; i < tout[v]; ++i) add_vertex(euler[i]);
    };
    auto clear_subtree = [&](int v) {
      for (int i = tin[v]; i < tout[v]; ++i)
        for (auto [c, d] : delta[euler[i]]) update(c, -d);
    };
    // DSU on tree。軽い子を処理しては消し、大きい子の結果に軽い子と自分の差分を足して答える。
    vector<int> ans(n);
    struct Task {
      int v, phase;
    };
    vector<Task> st{{0, 0}};
    while (!st.empty()) {
      const int v = st.back().v, ph = st.back().phase;
      if (ph == 0) {
        st.back().phase = 1;
        for (int u : g[v])
          if (par[u] == v && u != heavy[v]) st.push_back({u, 0});
      } else if (ph == 1) {
        st.back().phase = 2;
        if (heavy[v] >= 0) st.push_back({heavy[v], 0});
      } else {
        for (int u : g[v])
          if (par[u] == v && u != heavy[v]) add_subtree(u);
        add_vertex(v);
        ans[v] = seg[1].first > 0 ? seg[1].second + 1 : 0;
        if (par[v] < 0 || heavy[par[v]] != v) clear_subtree(v);
        st.pop_back();
      }
    }
    return ans;
  }
};
