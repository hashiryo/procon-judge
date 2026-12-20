#pragma once
// pj testdata crosscheck の愚直解。すべての単純道を DFS で試し、いちばん長いものの頂点の数を返す。
// 小さい入力 (seed 1000 以上、n <= 12) だけを想定する。
#include <array>
#include <cassert>
#include <vector>

inline int solve(int n, const std::vector<std::array<int, 2>> &es) {
  assert(n <= 12);
  if (n == 0) return 0;
  std::vector<unsigned> adj(n, 0);
  for (const auto &e : es) {
    const int u = e[0], v = e[1];
    assert(0 <= u && u < n && 0 <= v && v < n);
    if (u == v) continue;
    adj[u] |= 1u << v;
    adj[v] |= 1u << u;
  }
  int best = 1;
  auto dfs = [&](auto &&self, int u, unsigned visited, int cur) -> void {
    if (cur > best) best = cur;
    const int remaining = n - __builtin_popcount(visited);
    if (cur + remaining <= best) return;
    for (unsigned nb = adj[u] & ~visited; nb; nb &= nb - 1) {
      const int v = __builtin_ctz(nb);
      self(self, v, visited | (1u << v), cur + 1);
    }
  };
  for (int s = 0; s < n; ++s) dfs(dfs, s, 1u << s, 1);
  return best;
}
