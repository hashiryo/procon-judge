#pragma once
// 今の Library の block_cut_tree (mylib/graph/block_cut_tree.hpp) で、頂点を 1 つ消したときの
// 残る連結成分の重みの最大を求める。
#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>
#include "mylib/graph/Graph.hpp"
#include "mylib/graph/block_cut_tree.hpp"

struct Solver {
  int n;
  const std::vector<long long> &w;
  Graph g;
  CSRArray<int> adj;
  std::vector<int> par;
  std::vector<long long> sw;  // 部分木の重みの和
  Solver(int n_, const std::vector<long long> &w_, const std::vector<std::array<int, 2>> &edges)
      : n(n_), w(w_), g(n_, edges.size()) {
    for (std::size_t i = 0; i < edges.size(); ++i) g[i] = Edge(edges[i][0], edges[i][1]);
  }
  void run() {
    adj = block_cut_tree(g).adjacency_vertex(0);
    const int k = adj.size();
    par.assign(k, -1);
    sw.assign(w.begin(), w.end());
    sw.resize(k, 0);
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
