#pragma once
// 愚直解 (突き合わせ用)。頂点の部分集合を全部試す。n <= 20 ほど。
#include <array>
#include <vector>
inline std::vector<int> solve(int n, const std::vector<std::array<int, 2>> &es) {
  std::vector<unsigned> adj(n, 0);
  for (auto [u, v] : es) {
    if (u == v) continue;
    adj[u] |= 1u << v;
    adj[v] |= 1u << u;
  }
  unsigned best = 0;
  int best_sz = -1;
  for (unsigned s = 0; s < (1u << n); ++s) {
    bool ok = true;
    for (unsigned t = s; t && ok; t &= t - 1) {
      const int v = __builtin_ctz(t);
      if (adj[v] & s) ok = false;
    }
    if (ok && __builtin_popcount(s) > best_sz) best_sz = __builtin_popcount(s), best = s;
  }
  std::vector<int> res;
  for (int v = 0; v < n; ++v)
    if (best >> v & 1) res.push_back(v);
  return res;
}
