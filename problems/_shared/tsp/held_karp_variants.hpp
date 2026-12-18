#pragma once
// 巡回のコストを返す Held–Karp の書き比べ用の写し。procon-judge の self-tsp の手元の値で比べた。
// どれも距離の行列 d (n 行 n 列、有向、辺の無い所は INF) を受け、巡回のコストを INF で返す。
//   ref_full: dp[S][v] を 2^n 個の S すべてについて持ち、S の頂点を u について回す
//             (submissions/reference.hpp と同じ形)
//   half:     始点 0 を固定し、0 を S に入れない半分の状態で、S' の頂点を u について回す
//   push:     同じ半分の状態で、dp[S][u] から v を 1 つ足す配る形
// 手元 (Apple M2 Max、load average 5〜7) の self-tsp の n = 20 の密な乱択では、ライブラリの
// traveling_salesman (int、AVX2) が 24 ms、half が 280 ms、push が 282 ms、ref_full が 337 ms だった。
#include <algorithm>
#include <cstddef>
#include <limits>
#include <vector>

template <class T> T held_karp_full(int n, const std::vector<std::vector<T>> &d) {
  const T INF = std::numeric_limits<T>::max() / 4;
  if (n <= 1) return 0;
  const int full = (1 << n) - 1;
  std::vector<T> dp((std::size_t)(1 << n) * n, INF);
  dp[(std::size_t)1 * n + 0] = 0;
  for (int S = 1; S <= full; ++S) {
    if (!(S & 1)) continue;
    for (int v = 1; v < n; ++v) {
      if (!(S >> v & 1)) continue;
      const int prev = S ^ (1 << v);
      T best = INF;
      for (int u = 0; u < n; ++u) {
        if (!(prev >> u & 1)) continue;
        const T cur = dp[(std::size_t)prev * n + u];
        if (cur >= INF || d[u][v] >= INF) continue;
        best = std::min(best, cur + d[u][v]);
      }
      dp[(std::size_t)S * n + v] = best;
    }
  }
  T best = INF;
  for (int v = 1; v < n; ++v)
    if (dp[(std::size_t)full * n + v] < INF && d[v][0] < INF) best = std::min(best, dp[(std::size_t)full * n + v] + d[v][0]);
  return best;
}

template <class T> T held_karp_half(int n, const std::vector<std::vector<T>> &d) {
  const T INF = std::numeric_limits<T>::max() / 4;
  if (n <= 1) return 0;
  const int k = n - 1, rows = 1 << k, full = rows - 1;
  std::vector<T> dp((std::size_t)rows * n, INF);
  dp[0] = 0;
  for (int S = 1; S < rows; ++S)
    for (int b = 0; b < k; ++b) {
      if (!(S >> b & 1)) continue;
      const int v = b + 1;
      const T *src = dp.data() + (std::size_t)(S ^ (1 << b)) * n;
      T best = INF;
      for (int u = 0; u < n; ++u) {
        if (src[u] >= INF || d[u][v] >= INF) continue;
        best = std::min(best, src[u] + d[u][v]);
      }
      dp[(std::size_t)S * n + v] = best;
    }
  T best = INF;
  for (int v = 1; v < n; ++v)
    if (dp[(std::size_t)full * n + v] < INF && d[v][0] < INF) best = std::min(best, dp[(std::size_t)full * n + v] + d[v][0]);
  return best;
}

template <class T> T held_karp_push(int n, const std::vector<std::vector<T>> &d) {
  const T INF = std::numeric_limits<T>::max() / 4;
  if (n <= 1) return 0;
  const int k = n - 1, rows = 1 << k, full = rows - 1;
  std::vector<T> dp((std::size_t)rows * n, INF);
  dp[0] = 0;
  for (int S = 0; S < rows; ++S) {
    for (int b = -1; b < k; ++b) {
      if (b >= 0 && !(S >> b & 1)) continue;
      const int u = b + 1;  // b = -1 は頂点 0
      const T x = dp[(std::size_t)S * n + u];
      if (x >= INF) continue;
      for (int c = 0; c < k; ++c) {
        if (S >> c & 1) continue;
        const int v = c + 1;
        if (d[u][v] >= INF) continue;
        T &to = dp[(std::size_t)(S | (1 << c)) * n + v];
        to = std::min(to, x + d[u][v]);
      }
    }
  }
  T best = INF;
  for (int v = 1; v < n; ++v)
    if (dp[(std::size_t)full * n + v] < INF && d[v][0] < INF) best = std::min(best, dp[(std::size_t)full * n + v] + d[v][0]);
  return best;
}
