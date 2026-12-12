#pragma once
// NeoLibrary の CentroidTree と DynamicTreeDistanceSum で解く。供給所の最適な頂点は、点分木を根から降りて、
// 隣の頂点で費用が下がる方の子の重心へ進んだ先にある。重心 c の子 b は、comp(b) が c から原木の辺 (c, w)
// でつながっているので、w での費用と c での費用を比べればよい。辺の長さを len として
// f(w) - f(c) = len (D - 2 W_w) だから、下がる向きは W_w > D / 2 の向きと一致し、そのような子は高々 1 つ。
// 費用は DynamicTreeDistanceSum の sum_distance で出す。w は原木を 0 を根にした先行順と部分木の区間から求める。
#include <array>
#include <cstddef>
#include <utility>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/tree/CentroidTree.hpp"
#include "neo/base/ds/tree/DynamicTreeDistanceSum.hpp"

struct Solver {
  int n, root = -1;
  std::vector<std::array<int, 3>> wes;              // 重みつきの辺
  std::vector<std::vector<std::pair<int, int>>> g;  // (隣, 重み)
  std::vector<int> par0, tin, tout;                 // 原木を 0 を根にした親と、先行順の区間
  CentroidTree<int> ct;
  DynamicTreeDistanceSum<int> ds;
  std::vector<int> attach;  // 重心 b の、親の重心から comp(b) へ入る原木の辺の相手
  Solver(int n_, const std::vector<std::array<int, 3>>& es)
      : n(n_), wes(es), g(std::size_t(n_)), par0(std::size_t(n_), -1), tin(std::size_t(n_), 0),
        tout(std::size_t(n_), 0), ct(n_, es), ds(ct), attach(std::size_t(n_), -1) {
    for (const auto& e : es) g[e[0]].push_back({e[1], e[2]}), g[e[1]].push_back({e[0], e[2]});
    // 原木を 0 を根にして先行順に並べ、部分木の区間 [tin, tout) を出す。
    std::vector<int> ord, st;
    ord.reserve(std::size_t(n_)), st.reserve(std::size_t(n_));
    if (n_ > 0) st.push_back(0), par0[0] = -1;
    while (!st.empty()) {
      const int v = st.back();
      st.pop_back();
      tin[v] = int(ord.size()), ord.push_back(v);
      for (const auto& [u, w] : g[v])
        if (u != par0[v]) par0[u] = v, st.push_back(u);
    }
    std::vector<int> sz(std::size_t(n_), 1);
    for (int i = int(ord.size()) - 1; i > 0; --i) sz[par0[ord[i]]] += sz[ord[i]];
    for (int v = 0; v < n_; ++v) tout[v] = tin[v] + sz[v];
    for (int v = 0; v < n_; ++v)
      if (ct.parent(v) < 0) {
        root = v;
        break;
      }
    // comp(b) の取付の辺の相手 w は、b が c の子の部分木にあればその子、なければ c の親。
    for (int b = 0; b < n_; ++b) {
      const int c = ct.parent(b);
      if (c < 0) continue;
      int w = par0[c];
      for (const auto& [y, wy] : g[c])
        if (par0[y] == c && tin[y] <= tin[b] && tin[b] < tout[y]) {
          w = y;
          break;
        }
      attach[b] = w;
    }
  }
  long long best_cost() {
    int c = root;
    for (;;) {
      const long long fc = ds.sum_distance(c);
      int nxt = -1;
      for (const int b : ct.children(c)) {
        if (ds.sum_distance(attach[b]) < fc) {
          nxt = b;
          break;
        }
      }
      if (nxt < 0) return fc;
      c = nxt;
    }
  }
  std::vector<long long> run(const std::vector<std::array<long long, 2>>& ops) {
    std::vector<long long> ans;
    ans.reserve(ops.size());
    for (const auto& e : ops) {
      ds.add(int(e[0]), e[1]);
      ans.push_back(best_cost());
    }
    return ans;
  }
};
