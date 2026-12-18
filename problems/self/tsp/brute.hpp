#pragma once
// 愚直解 (pj testdata crosscheck 用)。0 を始点に固定し、ほかの頂点の順列を全部試す。
// n <= 9 の小さい入力だけを想定する。
#include <algorithm>
#include <numeric>
#include <vector>
#include "pj.hpp"

inline int solve(int n, const std::vector<std::vector<int>> &dist) {
  const int INF = 1 << 29;
  if (n <= 1) return 0;
  std::vector<int> p(n - 1);
  std::iota(p.begin(), p.end(), 1);
  int best = INF;
  do {
    int prev = 0;
    int sum = 0;
    bool ok = true;
    for (const int v : p) {
      if (dist[prev][v] >= INF) {
        ok = false;
        break;
      }
      sum += dist[prev][v], prev = v;
    }
    if (ok && dist[prev][0] < INF) best = std::min(best, sum + dist[prev][0]);
  } while (std::next_permutation(p.begin(), p.end()));
  return best >= INF ? -1 : best;
}
