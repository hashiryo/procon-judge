#pragma once
// 期待出力を作る参照実装 (ライブラリを読まない)。素直な bit DP。
// dp[S][v] を「S の頂点をちょうど通って v で終わる道の最長の頂点の数」とし、S の昇順に埋める。
// S から v を外した T = S \ {v} について、v の隣 u で T をちょうど通って終わる道の dp[T][u] の最大に
// 1 を足したものが dp[S][v] で、どれも 0 なら 0 (S をちょうど通って v で終わる道は無い) とする。
// 答えは dp[S][v] の最大。
#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <vector>

inline int solve(int n, const std::vector<std::array<int, 2>> &es) {
  if (n == 0) return 0;
  std::vector<unsigned> adj(n, 0);
  for (const auto &e : es) {
    const int u = e[0], v = e[1];
    assert(0 <= u && u < n && 0 <= v && v < n);
    if (u == v) continue;
    adj[u] |= 1u << v;
    adj[v] |= 1u << u;
  }
  const int lim = 1 << n;
  std::vector<int> dp((std::size_t)lim * n, 0);
  for (int v = 0; v < n; ++v) dp[(std::size_t)(1 << v) * n + v] = 1;
  int ans = 1;
  for (int S = 1; S < lim; ++S) {
    if ((S & (S - 1)) == 0) continue;
    for (int v = 0; v < n; ++v) {
      if (!(S >> v & 1)) continue;
      const int T = S ^ (1 << v);
      int best = 0;
      for (int u = 0; u < n; ++u)
        if ((T >> u & 1) && (adj[v] >> u & 1)) {
          const int x = dp[(std::size_t)T * n + u];
          if (x > best) best = x;
        }
      if (best) {
        dp[(std::size_t)S * n + v] = best + 1;
        if (best + 1 > ans) ans = best + 1;
      }
    }
  }
  return ans;
}
