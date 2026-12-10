#pragma once
// https://atcoder.jp/contests/arc062/tasks/arc062_d
// block-cut 木と数珠 (NeoLibrary の block_cut_tree、ZMod、Factorial で書いた写し)
#include <array>
#include <numeric>
#include <vector>
#include "neo/algo/decide/graph/block_cut_tree.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/factorial.hpp"
#include "neo/base/core/graph/adjacency.hpp"

struct Solver {
  using Mint = ZMod<1000000007>;
  int n, k;
  std::vector<std::array<int, 2>> g;
  Mint ans;
  Solver(int n_, int k_, const std::vector<std::array<int, 2>> &edges) : n(n_), k(k_), g(edges) {}
  void run() {
    Factorial<Mint> F;
    const auto bct = block_cut_tree(n, g);
    const auto bcta = adjacency_vertex(bct.n, bct.es, Dir::both);
    const int bn = bct.n;
    std::vector<std::vector<int>> es(bn - n);
    for (int e = (int)g.size(); e--;) {
      auto [s, d] = g[e];
      int x = -1;
      for (int u : bcta[s])
        for (int v : bcta[d])
          if (u == v) x = u;
      es[x - n].push_back(e);
    }
    ans = 1;
    for (int i = n; i < bn; ++i) {
      const int m = bcta[i].size();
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
      for (int u : bcta[i]) is_cyc &= (deg[u] == 2);
      if (is_cyc) {
        Mint cnt = 0;
        for (int j = 1; j <= m; ++j) cnt += Mint(k).pow(std::gcd(m, j));
        cnt /= m;
        ans *= cnt;
      } else ans *= F.nHr(k, (int)es[i - n].size());
    }
  }
  long long answer() const { return ans.val(); }
};
