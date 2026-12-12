#pragma once
// 期待出力を作る参照実装。重心分解を自前で回し、重心ごとに、枝 (子の成分) から重心までの距離の多重集合を持つ。
// ある重心 c について、枝の最大のうち大きい 2 つ (c 自身が有効なら 0 も枝とみなす) の和が、c を通る 2 頂点の
// 最遠の候補になる。全部の重心の候補の最大が答え。切り替えは、v の祖先の枝の多重集合から入れ替え、
// 枝の最大が変わったら重心の候補を作り直して、全体の多重集合を更新する。再帰しない。
#include <algorithm>
#include <array>
#include <cstddef>
#include <set>
#include <utility>
#include <vector>
#include "pj.hpp"

struct Solver {
  int n, cnt = 0;
  std::vector<std::vector<std::pair<int, int>>> g;      // (隣, 1)
  std::vector<int> par;                                 // 点分木の親 (根は -1)
  std::vector<char> act;                                // 明かりが消えている (有効な) 頂点
  // v の祖先の並び。手前 (v 側) が先頭で、(重心 c, dist(v, c))。
  std::vector<std::vector<std::array<int, 2>>> rec;
  std::vector<std::multiset<int>> brs;  // 根でない重心 b の枝の、親の重心からの距離
  std::vector<std::multiset<int>> top;  // 重心ごとの、枝の最大
  std::vector<int> ansv;                // 重心ごとの今の候補 (無ければ -1)
  std::multiset<int> all;               // 重心ごとの候補の集まり

  Solver(int n_, const std::vector<std::array<int, 2>>& es)
      : n(n_), g(std::size_t(n_)), par(std::size_t(n_), -1), act(std::size_t(n_), 0),
        rec(std::size_t(n_)), brs(std::size_t(n_)), top(std::size_t(n_)), ansv(std::size_t(n_), -1) {
    if (n <= 0) return;
    for (const auto& e : es) g[e[0]].push_back({e[1], 1}), g[e[1]].push_back({e[0], 1});
    // 重心分解。成分を集めて重心を選び、重心からの距離を成分の頂点に配る。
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
      // 重心 c からの距離を成分の頂点に配り、祖先の並びに積む。
      q.clear(), q.push_back(c), p2[c] = -1, dist[c] = 0;
      for (std::size_t i = 0; i < q.size(); ++i) {
        const int v = q[i];
        rec[v].push_back({c, dist[v]});
        for (const auto& [to, w] : g[v])
          if (!dead[to] && to != p2[v]) p2[to] = v, dist[to] = dist[v] + w, q.push_back(to);
      }
      dead[c] = 1;
      for (const auto& [to, w] : g[c])
        if (!dead[to]) stk.push_back({to, c});
    }
    // 積んだ並びは根から手前への順なので反転する。
    for (int v = 0; v < n; ++v) std::reverse(rec[v].begin(), rec[v].end());
    // 最初は全部の明かりが消えている。全頂点を枝に入れる。
    for (int v = 0; v < n; ++v) {
      act[v] = 1;
      for (std::size_t i = 1; i < rec[v].size(); ++i) brs[rec[v][i - 1][0]].insert(rec[v][i][1]);
    }
    cnt = n;
    // 枝の最大から重心の候補を作る。
    for (int b = 0; b < n; ++b)
      if (par[b] >= 0 && !brs[b].empty()) top[par[b]].insert(*brs[b].rbegin());
    for (int c = 0; c < n; ++c) {
      const int got = value(c);
      ansv[c] = got;
      if (got >= 0) all.insert(got);
    }
  }
  // 重心 c の候補 (枝の最大の大きい 2 つの和。足りなければ -1)。
  int value(int c) const {
    int x = -1, y = -1;
    auto it = top[c].rbegin();
    if (it != top[c].rend()) x = *it++;
    if (it != top[c].rend()) y = *it;
    if (act[c]) {
      if (x < 0) x = 0;
      else if (y < 0) y = 0;
    }
    return y >= 0 ? x + y : -1;
  }
  void update(int c) {
    const int got = value(c);
    if (got == ansv[c]) return;
    if (ansv[c] >= 0) all.erase(all.find(ansv[c]));
    if (got >= 0) all.insert(got);
    ansv[c] = got;
  }
  void toggle(int v) {
    const bool b = !act[v];
    act[v] = b, cnt += b ? 1 : -1;
    update(v);
    for (std::size_t i = 1; i < rec[v].size(); ++i) {
      const int b0 = rec[v][i - 1][0], c = rec[v][i][0], d = rec[v][i][1];
      auto& ms = brs[b0];
      const int old = ms.empty() ? -1 : *ms.rbegin();
      if (b) ms.insert(d);
      else ms.erase(ms.find(d));
      const int now = ms.empty() ? -1 : *ms.rbegin();
      if (old != now) {
        auto& tp = top[c];
        if (old >= 0) tp.erase(tp.find(old));
        if (now >= 0) tp.insert(now);
        update(c);
      }
    }
  }
  std::vector<long long> run(const std::vector<std::array<int, 2>>& ops) {
    std::vector<long long> ans;
    ans.reserve(ops.size());
    for (const auto& e : ops) {
      if (e[0] == 0) toggle(int(e[1]));
      else ans.push_back(cnt == 0 ? -1 : cnt == 1 ? 0 : *all.rbegin());
    }
    return ans;
  }
};
