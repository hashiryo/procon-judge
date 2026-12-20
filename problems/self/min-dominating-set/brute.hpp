#pragma once
// pj testdata crosscheck の愚直解。頂点の部分集合をすべて試し、支配集合のうち大きさがいちばん小さいものを
// 返す。小さい入力 (seed 1000 以上、n <= 16) だけを想定する。
#include <cassert>
#include <cstdint>
#include <utility>
#include <vector>

inline std::vector<int> solve(int n, const std::vector<std::pair<int, int>> &edges) {
  assert(n <= 16);
  if (n == 0) return {};
  std::vector<unsigned int> nv(n, 0);
  for (int v = 0; v < n; ++v) nv[v] = 1u << v;
  for (auto [u, v] : edges) {
    assert(0 <= u && u < n && 0 <= v && v < n);
    if (u == v) continue;
    nv[u] |= 1u << v;
    nv[v] |= 1u << u;
  }
  const unsigned int full = (1u << n) - 1;
  const int lim = 1 << n;
  std::vector<unsigned int> dom(lim, 0);
  int best = -1, best_mask = 0;
  for (int mask = 1; mask < lim; ++mask) {
    int b = __builtin_ctz((unsigned)mask);
    dom[mask] = dom[mask ^ (1 << b)] | nv[b];
    if (dom[mask] == full) {
      int cnt = __builtin_popcount((unsigned)mask);
      if (best < 0 || cnt < best) best = cnt, best_mask = mask;
    }
  }
  std::vector<int> res;
  for (int i = 0; i < n; ++i)
    if (best_mask >> i & 1) res.push_back(i);
  return res;
}
