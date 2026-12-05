#pragma once
#include <array>
#include <cstddef>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/tree/LongPathDecomposition.hpp"
#include "neo/base/ds/tree/Tree.hpp"
// NeoLibrary の骨格 Tree と長さ優先の分解 (LongPathDecomposition) で解く。骨格を組み、長い子の道ごとに
// 深さの DP の区間を配り、長い子でない子の段を親へ足していく。DP の配列は 1 本で、0 で埋めない。
struct Solver {
  int n;
  const std::vector<std::array<int, 2>> &es;
  Solver(int n_, const std::vector<std::array<int, 2>> &es_) : n(n_), es(es_) {}
  std::vector<int> run() {
    std::vector<int> ans(std::size_t(n), 0);
    if (n <= 0) return ans;
    Tree t(n, es);
    LongPathDecomposition lp(t);
    std::vector<int> dp(static_cast<std::size_t>(lp.array_size()));
    for (int i = n; i-- > 0;) {
      const int v = t.to_vertex(i), base = lp.index(v), lc = lp.long_child(v);
      dp[base] = 1;
      // 長い子の答えを 1 つずらした所から始め、併合で値を足すたびに (数, 深さ) の最大を直す。
      int best = lc >= 0 ? ans[lc] + 1 : 0;
      lp.merge_children(v, [&](int dst, int src, int len) {
        for (int j = 0; j < len; ++j) {
          dp[dst + j] += dp[src + j];
          const int d = dst + j - base;
          if (dp[base + d] > dp[base + best] || (dp[base + d] == dp[base + best] && d < best)) best = d;
        }
      });
      // 最大の数が 1 なら、深さ 0 (自分だけ) と同じ数なので浅い方を取る。
      if (dp[base + best] == 1) best = 0;
      ans[v] = best;
    }
    return ans;
  }
};
