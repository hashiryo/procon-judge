#pragma once
// NeoLibrary の block_cut_tree (neo/algo/decide/graph/block_cut_tree.hpp) で、頂点を 1 つ消したときの
// 残る連結成分の重みの最大を求める。
#include <algorithm>
#include <array>
#include <vector>
#include "neo/algo/decide/graph/block_cut_tree.hpp"
#include "neo/base/core/graph/adjacency.hpp"

struct Solver {
  int n;
  const std::vector<long long> &w;
  std::vector<std::array<int, 2>> es;
  CSR<int> adj;
  std::vector<int> par;
  std::vector<long long> sw;  // 部分木の重みの和
  Solver(int n_, const std::vector<long long> &w_, const std::vector<std::array<int, 2>> &edges)
      : n(n_), w(w_), es(edges) {}
  void run() {
    const auto bct = block_cut_tree(n, es);
    adj = adjacency_vertex(bct.n, bct.es, Dir::both);
    const int k = bct.n;
    par.assign(k, -1);
    sw.resize(k, 0);
    for (int v = 0; v < n; ++v) sw[v] = w[v];
    auto dfs = [&](auto &&dfs, int v, int p) -> void {
      par[v] = p;
      for (int u : adj[v])
        if (u != p) dfs(dfs, u, v), sw[v] += sw[u];
    };
    dfs(dfs, 0, -1);
  }
  std::vector<long long> answer() const {
    std::vector<long long> res(n);
    for (int v = 0; v < n; ++v) {
      long long ans = sw[0] - sw[v];
      for (int u : adj[v])
        if (u != par[v]) ans = std::max(ans, sw[u]);
      res[v] = ans;
    }
    return res;
  }
};
