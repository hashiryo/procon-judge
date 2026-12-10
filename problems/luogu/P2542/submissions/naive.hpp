#pragma once
#include <algorithm>
#include <array>
#include <map>
#include <numeric>
#include <queue>
#include <utility>
#include <vector>

// 愚直解。操作を順に見て、クエリのたびに今のグラフの静的な二辺連結成分と橋の木を作り直し、
// u と v の間の橋の本数を橋の木の幅優先で数える。大きいケースでは時間が足りず TLE になる。
struct Solver {
  int n;
  explicit Solver(int n) : n(n) {}
  static std::pair<int, int> key(int u, int v) { return u < v ? std::pair{u, v} : std::pair{v, u}; }

  // 今の辺の列から、2ECC と橋の森を作り、u-v の橋の本数を返す。
  int count_bridges(const std::vector<std::array<int, 2>> &es, int u, int v) const {
    const int m = (int)es.size();
    std::vector<std::vector<std::pair<int, int>>> adj(n);
    for (int i = 0; i < m; ++i) {
      const int a = es[i][0], b = es[i][1];
      adj[a].push_back({b, i});
      adj[b].push_back({a, i});
    }
    // 橋を反復の深さ優先で求める。親への辺は辺の番号で 1 本だけ飛ばす (多重辺は後ろ向きの辺)。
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
    // 橋でない辺で union-find をまとめ、成分の番号を振る。
    std::vector<int> p(n), comp(n, -1), csize;
    std::iota(p.begin(), p.end(), 0);
    auto find = [&](auto &&self, int x) -> int { return p[x] == x ? x : p[x] = self(self, p[x]); };
    for (int i = 0; i < m; ++i)
      if (!isbr[i]) {
        const int a = find(find, es[i][0]), b = find(find, es[i][1]);
        if (a != b) p[a] = b;
      }
    int ncomp = 0;
    for (int x = 0; x < n; ++x) {
      const int r = find(find, x);
      if (comp[r] < 0) comp[r] = ncomp++, csize.push_back(0);
      comp[x] = comp[r];
      ++csize[comp[x]];
    }
    std::vector<std::vector<int>> forest(ncomp);
    for (int i = 0; i < m; ++i)
      if (isbr[i]) {
        const int a = comp[es[i][0]], b = comp[es[i][1]];
        forest[a].push_back(b), forest[b].push_back(a);
      }
    // 橋の森の幅優先で、comp[u] から comp[v] までの辺の数を数える。
    const int s = comp[u], t = comp[v];
    if (s == t) return 0;
    std::vector<int> dist(ncomp, -1);
    std::queue<int> qu;
    dist[s] = 0, qu.push(s);
    while (!qu.empty()) {
      const int x = qu.front();
      qu.pop();
      if (x == t) return dist[x];
      for (int y : forest[x])
        if (dist[y] < 0) dist[y] = dist[x] + 1, qu.push(y);
    }
    return -1;  // 連結でない (問題の保証の外)
  }

  std::vector<int> solve(const std::vector<std::array<int, 2>> &edges,
                         const std::vector<std::array<int, 3>> &ops) {
    std::map<std::pair<int, int>, int> alive;
    for (const auto &e : edges) ++alive[key(e[0], e[1])];
    std::vector<int> ans;
    for (const auto &o : ops) {
      if (o[0] == 0) {
        --alive[key(o[1], o[2])];
      } else {
        std::vector<std::array<int, 2>> es;
        for (const auto &[k, c] : alive)
          for (int i = 0; i < c; ++i) es.push_back({k.first, k.second});
        ans.push_back(count_bridges(es, o[1], o[2]));
      }
    }
    return ans;
  }
};
