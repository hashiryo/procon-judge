#pragma once
// https://atcoder.jp/contests/arc062/tasks/arc062_d
// block-cut 木と数珠 (今の Library の block_cut_tree、ModInt、FactorialPrecalculation で書いた写し)
#include <array>
#include <cstddef>
#include <numeric>
#include <vector>
#include "mylib/algebra/ModInt.hpp"
#include "mylib/counting/FactorialPrecalculation.hpp"
#include "mylib/graph/Graph.hpp"
#include "mylib/graph/block_cut_tree.hpp"

struct Solver {
  using Mint = ModInt<int(1e9 + 7)>;
  int n, k;
  Graph g;
  Mint ans;
  Solver(int n_, int k_, const std::vector<std::array<int, 2>> &edges)
      : n(n_), k(k_), g(n_, edges.size()) {
    for (std::size_t i = 0; i < edges.size(); ++i) g[i] = Edge(edges[i][0], edges[i][1]);
  }
  void run() {
    using F = FactorialPrecalculation<Mint>;
    const auto bct = block_cut_tree(g).adjacency_vertex(0);
    const int bn = bct.size();
    std::vector<std::vector<int>> es(bn - n);
    for (int e = (int)g.size(); e--;) {
      auto [s, d] = g[e];
      int x = -1;
      for (int u : bct[s])
        for (int v : bct[d])
          if (u == v) x = u;
      es[x - n].push_back(e);
    }
    ans = 1;
    for (int i = n; i < bn; ++i) {
      const int m = bct[i].size();
      if (m == 2) {
        ans *= k;
        continue;
      }
      std::vector<int> deg(n);
      for (int e : es[i - n]) {
        auto [a, b] = g[e];
        ++deg[a], ++deg[b];
      }
      bool is_cyc = true;
      for (int u : bct[i]) is_cyc &= (deg[u] == 2);
      if (is_cyc) {
        Mint cnt = 0;
        for (int j = 1; j <= m; ++j) cnt += Mint(k).pow(std::gcd(m, j));
        cnt /= m;
        ans *= cnt;
      } else ans *= F::nHr(k, es[i - n].size());
    }
  }
  long long answer() const { return ans.val(); }
};
