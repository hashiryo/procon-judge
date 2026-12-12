#pragma once
// 期待出力を作る参照実装。重心分解を自前で回して点分木を作り、重心 c ごとに、c の成分の兵力の和 S_c と、
// c からの距離つきの和 D_c、根でない重心 c に親の重心から測った和 U_c を持つ。費用は祖先をたどって
// 出す。供給所の最適な頂点は、点分木を根から降りて、原木の隣の頂点のうち兵力が全体の半分を超える向きへ
// 進んだ先にある。向きの兵力は、原木を 0 を根にした先行順の Fenwick 木の部分木和で求める。再帰しない。
#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>
#include <vector>
#include "pj.hpp"

struct Solver {
  int n, root = -1;
  std::vector<std::vector<std::pair<int, int>>> g;  // (隣, 重み)
  std::vector<int> par0, tin, tout;                 // 原木を 0 を根にした親と、先行順の区間
  std::vector<long long> bit;                       // 先行順の点加算・部分木和の Fenwick 木
  std::vector<int> par;                             // 点分木の親
  std::vector<std::vector<int>> ch;                 // 点分木の子
  // 頂点 v の祖先の並び。手前 (v 側) が先頭。(点分木の重心 c, dist(v, c), dist(v, 親(c)))
  std::vector<std::vector<std::array<long long, 3>>> rec;
  std::vector<long long> s, d, u;  // 成分の兵力の和、重心からの距離つきの和、親の重心から測った和
  long long total = 0;

  Solver(int n_, const std::vector<std::array<int, 3>>& es)
      : n(n_), g(std::size_t(n_)), par0(std::size_t(n_), -1), tin(std::size_t(n_), 0), tout(std::size_t(n_), 0),
        par(std::size_t(n_), -1), ch(std::size_t(n_)), rec(std::size_t(n_)), s(std::size_t(n_), 0),
        d(std::size_t(n_), 0), u(std::size_t(n_), 0) {
    if (n <= 0) return;
    for (const auto& e : es) {
      const int a = e[0], b = e[1];
      g[a].push_back({b, e[2]}), g[b].push_back({a, e[2]});
    }
    // 原木を 0 を根にして先行順に並べ、部分木の区間 [tin, tout) を出す。
    std::vector<int> ord, st;
    ord.reserve(std::size_t(n)), st.reserve(std::size_t(n));
    st.push_back(0);
    while (!st.empty()) {
      const int v = st.back();
      st.pop_back();
      tin[v] = int(ord.size()), ord.push_back(v);
      for (const auto& [to, w] : g[v])
        if (to != par0[v]) par0[to] = v, st.push_back(to);
    }
    std::vector<int> sz(std::size_t(n), 1);
    for (int i = n - 1; i > 0; --i) sz[par0[ord[i]]] += sz[ord[i]];
    for (int v = 0; v < n; ++v) tout[v] = tin[v] + sz[v];
    bit.assign(std::size_t(n) + 1, 0);
    // 重心分解。成分を集めて重心を選び、重心からの重みつき距離を成分の頂点に配る。
    std::vector<char> dead(std::size_t(n), 0);
    std::vector<int> p1(std::size_t(n), -1), p2(std::size_t(n), -1), csz(std::size_t(n), 0);
    std::vector<int> dist(std::size_t(n), 0);
    std::vector<int> comp, q;
    comp.reserve(std::size_t(n)), q.reserve(std::size_t(n));
    std::vector<std::pair<int, int>> stk;
    stk.reserve(std::size_t(n));
    stk.push_back({0, -1});
    while (!stk.empty()) {
      const int r = stk.back().first, pc = stk.back().second;
      stk.pop_back();
      comp.clear(), comp.push_back(r), p1[r] = -1;
      for (std::size_t i = 0; i < comp.size(); ++i) {
        const int v = comp[i];
        for (const auto& [to, w] : g[v])
          if (!dead[to] && to != p1[v]) p1[to] = v, comp.push_back(to);
      }
      const int total_comp = int(comp.size());
      for (int i = total_comp; i--;) {
        const int v = comp[i];
        int s2 = 1;
        for (const auto& [to, w] : g[v])
          if (!dead[to] && p1[to] == v) s2 += csz[to];
        csz[v] = s2;
      }
      int c = r;
      for (const int v : comp) {
        int mx = total_comp - csz[v];
        for (const auto& [to, w] : g[v])
          if (!dead[to] && p1[to] == v && csz[to] > mx) mx = csz[to];
        if (mx * 2 <= total_comp) {
          c = v;
          break;
        }
      }
      par[c] = pc;
      if (pc >= 0) ch[pc].push_back(c);
      else root = c;
      // 重心 c からの重みつき距離を成分の頂点に配り、祖先の並びに積む。
      q.clear(), q.push_back(c), p2[c] = -1, dist[c] = 0;
      for (std::size_t i = 0; i < q.size(); ++i) {
        const int v = q[i];
        rec[v].push_back({c, dist[v], 0});
        for (const auto& [to, w] : g[v])
          if (!dead[to] && to != p2[v]) p2[to] = v, dist[to] = dist[v] + w, q.push_back(to);
      }
      dead[c] = 1;
      for (const auto& [to, w] : g[c])
        if (!dead[to]) stk.push_back({to, c});
    }
    // 積んだ並びは根から手前への順なので反転し、親の重心までの距離 (1 つ上の祖先の距離) を入れる。
    for (int v = 0; v < n; ++v) {
      auto& rv = rec[v];
      std::reverse(rv.begin(), rv.end());
      for (std::size_t i = 0; i < rv.size(); ++i) rv[i][2] = i + 1 < rv.size() ? rv[i + 1][1] : 0;
    }
  }
  void bit_add(int i, long long x) {
    for (++i; i <= n; i += i & -i) bit[std::size_t(i)] += x;
  }
  long long bit_sum(int i) const {  // [0, i)
    long long r = 0;
    for (; i > 0; i -= i & -i) r += bit[std::size_t(i)];
    return r;
  }
  long long sub_sum(int v) const { return bit_sum(tout[v]) - bit_sum(tin[v]); }
  void add(int v, long long e) {
    total += e;
    bit_add(tin[v], e);
    for (const auto& r : rec[v]) {
      const int c = int(r[0]);
      s[c] += e, d[c] += e * r[1];
      if (par[c] >= 0) u[c] += e * r[2];
    }
  }
  // 供給所を x に置いたときの費用。
  long long cost_at(int x) const {
    long long ans = d[x];
    const auto& r = rec[x];
    for (std::size_t i = 1; i < r.size(); ++i) {
      const int c = int(r[i][0]), b = int(r[i - 1][0]);
      const long long dc = r[i][1];
      ans += d[c] + s[c] * dc - u[b] - s[b] * dc;
    }
    return ans;
  }
  // 費用を最小にする頂点。原木の隣のうち、兵力が全体の半分を超える向きの重心木の子へ降りる。
  long long best_cost() {
    int c = root;
    for (;;) {
      int nxt = -1;
      const long long sub_c = sub_sum(c);
      for (const auto& [w, wlen] : g[c]) {
        const long long wt = (par0[w] == c) ? sub_sum(w) : total - sub_c;
        if (2 * wt > total) {
          nxt = w;
          break;
        }
      }
      if (nxt < 0) break;
      // nxt を含む c の重心木の子。c が nxt の祖先でなければ (起きない)、止まる。
      int b = -1;
      for (std::size_t i = 1; i < rec[nxt].size(); ++i)
        if (int(rec[nxt][i][0]) == c) {
          b = int(rec[nxt][i - 1][0]);
          break;
        }
      if (b < 0) break;
      c = b;
    }
    return cost_at(c);
  }
  std::vector<long long> run(const std::vector<std::array<long long, 2>>& ops) {
    std::vector<long long> ans;
    ans.reserve(ops.size());
    for (const auto& e : ops) {
      add(int(e[0]), e[1]);
      ans.push_back(best_cost());
    }
    return ans;
  }
};
