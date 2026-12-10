#pragma once
#include <algorithm>
#include <array>
#include <numeric>
#include <queue>
#include <utility>
#include <vector>

// 愚直解。クエリのたびに今のグラフの静的な二辺連結成分と橋の木を作り直し、ブロックの値
// (成分内の地点の値の和) を道に沿って足す。大きいケースでは時間が足りず TLE になる。
struct Solver {
  int n;
  std::vector<long long> a;
  std::vector<std::array<int, 2>> es;
  Solver(int n, const std::vector<long long> &a) : n(n), a(a) {}
  void link(int u, int v) { es.push_back({u, v}); }
  void set_value(int u, long long x) { a[u] = x; }

  long long query(int u, int v) const {
    const int m = (int)es.size();
    std::vector<std::vector<std::pair<int, int>>> adj(n);
    for (int i = 0; i < m; ++i) {
      const int x = es[i][0], y = es[i][1];
      adj[x].push_back({y, i});
      adj[y].push_back({x, i});
    }
    // 橋を反復の深さ優先で求める。親への辺は辺の番号で 1 本だけ飛ばす。
    std::vector<int> tin(n, -1), low(n, 0), it(n, 0), pe(n, -1), pv(n, -1), st;
    std::vector<char> isbr(m, 0);
    int timer = 0;
    for (int root = 0; root < n; ++root) {
      if (tin[root] >= 0) continue;
      tin[root] = low[root] = timer++;
      st.push_back(root);
      while (!st.empty()) {
        const int x = st.back();
        if (it[x] == (int)adj[x].size()) {
          st.pop_back();
          if (pv[x] >= 0) {
            const int p = pv[x];
            low[p] = std::min(low[p], low[x]);
            if (low[x] > tin[p]) isbr[pe[x]] = 1;
          }
          continue;
        }
        const auto [to, id] = adj[x][it[x]++];
        if (id == pe[x]) continue;
        if (tin[to] < 0) {
          pe[to] = id, pv[to] = x;
          tin[to] = low[to] = timer++;
          st.push_back(to);
        } else {
          low[x] = std::min(low[x], tin[to]);
        }
      }
    }
    // 橋でない辺を union-find でまとめ、成分の値 (地点の値の和) を作る。
    std::vector<int> p(n), comp(n, -1);
    std::vector<long long> bval;
    std::iota(p.begin(), p.end(), 0);
    auto find = [&](auto &&self, int x) -> int { return p[x] == x ? x : p[x] = self(self, p[x]); };
    for (int i = 0; i < m; ++i)
      if (!isbr[i]) {
        const int x = find(find, es[i][0]), y = find(find, es[i][1]);
        if (x != y) p[x] = y;
      }
    int ncomp = 0;
    for (int x = 0; x < n; ++x) {
      const int r = find(find, x);
      if (comp[r] < 0) comp[r] = ncomp++, bval.push_back(0);
      comp[x] = comp[r];
    }
    for (int x = 0; x < n; ++x) bval[comp[x]] += a[x];
    // 橋の森を作る。
    std::vector<std::vector<int>> forest(ncomp);
    for (int i = 0; i < m; ++i)
      if (isbr[i]) {
        const int x = comp[es[i][0]], y = comp[es[i][1]];
        forest[x].push_back(y), forest[y].push_back(x);
      }
    // 幅優先で道のブロックをたどり、値を足す。
    const int s = comp[u], t = comp[v];
    std::vector<int> par(ncomp, -2);
    std::queue<int> qu;
    par[s] = -1, qu.push(s);
    while (!qu.empty()) {
      const int x = qu.front();
      qu.pop();
      if (x == t) break;
      for (int y : forest[x])
        if (par[y] == -2) par[y] = x, qu.push(y);
    }
    if (par[t] == -2) return -1;
    long long ret = 0;
    for (int x = t;; x = par[x]) {
      ret += bval[x];
      if (x == s) break;
    }
    return ret;
  }
};
