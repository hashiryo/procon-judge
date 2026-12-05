#pragma once
// 期待出力を作る参照実装。長さ優先の分解とも、各部分木を 1 頂点ずつ回る愚直解 (brute.hpp) とも別に書いた、
// DSU on tree (sack)。部分木が最大の子 (重い子) の列を残し、重い子でない子の部分木はそのつど足して消す。
// 深さごとの頂点数を 1 本の配列で数え、数を増やすたびに (数, 深さ) の最大を直す。O(N log N)、再帰しない。
#include <algorithm>
#include <array>
#include <utility>
#include <vector>

struct Solver {
  int n;
  const vector<array<int, 2>> &es;
  vector<int> ans, cnt, par, dep, sz, heavy, tin, ord, cc, cs;
  Solver(int n_, const vector<array<int, 2>> &es_) : n(n_), es(es_) {}

  vector<int> run() {
    ans.assign(n, 0);
    if (n <= 0) return ans;
    // 隣接の CSR。
    vector<int> astart(n + 1, 0), ato(2 * size_t(n - 1));
    for (const auto &e : es) ++astart[e[0] + 1], ++astart[e[1] + 1];
    for (int v = 0; v < n; ++v) astart[v + 1] += astart[v];
    {
      vector<int> f(astart.begin(), astart.end() - 1);
      for (const auto &e : es) ato[f[e[0]]++] = e[1], ato[f[e[1]]++] = e[0];
    }
    // 根 0 から幅優先。親と深さと、親が子より先に来る順。
    par.assign(n, -2), dep.assign(n, 0);
    vector<int> bfs;
    bfs.reserve(n), bfs.push_back(0), par[0] = -1;
    for (size_t i = 0; i < bfs.size(); ++i) {
      const int v = bfs[i];
      for (int j = astart[v]; j < astart[v + 1]; ++j) {
        const int u = ato[j];
        if (par[u] != -2) continue;
        par[u] = v, dep[u] = dep[v] + 1, bfs.push_back(u);
      }
    }
    // 子の CSR。
    cc.assign(n + 1, 0), cs.assign(size_t(n - 1), 0);
    for (int v = 1; v < n; ++v) ++cc[par[v] + 1];
    for (int v = 0; v < n; ++v) cc[v + 1] += cc[v];
    {
      vector<int> f(cc.begin(), cc.end() - 1);
      for (int v = 1; v < n; ++v) cs[f[par[v]]++] = v;
    }
    // 部分木の大きさと、部分木が最大の子。
    sz.assign(n, 1), heavy.assign(n, -1);
    for (int i = n; i-- > 0;)
      if (par[bfs[i]] >= 0) sz[par[bfs[i]]] += sz[bfs[i]];
    for (int i = n; i-- > 1;) {
      const int v = bfs[i], p = par[v];
      if (heavy[p] < 0 || sz[v] > sz[heavy[p]]) heavy[p] = v;
    }
    // 行きがけ順。部分木は [tin[v], tin[v] + sz[v]) に入る。
    tin.assign(n, 0), ord.assign(n, 0);
    {
      vector<int> it(n, 0), st;
      st.reserve(n);
      int timer = 0;
      st.push_back(0), tin[0] = 0, ord[timer++] = 0;
      while (!st.empty()) {
        const int v = st.back();
        if (it[v] < cc[v + 1] - cc[v]) {
          const int c = cs[cc[v] + it[v]++];
          tin[c] = timer, ord[timer++] = c;
          st.push_back(c);
        } else
          st.pop_back();
      }
    }
    // DSU on tree。重い子の列は残し、重い子でない子の部分木は足して消す。
    vector<char> keep(n, 0);
    keep[0] = 1;
    for (int v = 1; v < n; ++v) keep[v] = (heavy[par[v]] == v);
    cnt.assign(n, 0);
    int bestCnt = 0, bestDep = 0;
    auto add = [&](int v) {
      const int d = dep[v];
      if (++cnt[d] > bestCnt || (cnt[d] == bestCnt && d < bestDep)) bestCnt = cnt[d], bestDep = d;
    };
    auto add_subtree = [&](int v) {
      for (int i = tin[v], r = tin[v] + sz[v]; i < r; ++i) add(ord[i]);
    };
    auto remove_subtree = [&](int v) {
      for (int i = tin[v], r = tin[v] + sz[v]; i < r; ++i) --cnt[dep[ord[i]]];
      bestCnt = 0, bestDep = 0;
    };
    vector<pair<int, char>> st;
    st.reserve(2 * size_t(n));
    st.push_back({0, 0});
    while (!st.empty()) {
      const auto [v, phase] = st.back();
      st.pop_back();
      if (!phase) {
        // 軽い子を先に、重い子を最後に処理する (重い子の列が残る)。
        st.push_back({v, 1});
        if (heavy[v] >= 0) st.push_back({heavy[v], 0});
        for (int j = cc[v + 1]; j-- > cc[v];)
          if (cs[j] != heavy[v]) st.push_back({cs[j], 0});
      } else {
        for (int j = cc[v]; j < cc[v + 1]; ++j)
          if (cs[j] != heavy[v]) add_subtree(cs[j]);
        add(v);
        ans[v] = bestDep - dep[v];
        if (!keep[v]) remove_subtree(v);
      }
    }
    return ans;
  }
};
