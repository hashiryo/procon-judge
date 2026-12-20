#pragma once
// pj testdata crosscheck の愚直解。n <= 20 ほどの小さいグラフで、頂点のすべての部分集合を見て、
// 両方にまたがる辺の数がいちばん多いものを返す。
#include <algorithm>
#include <array>
#include <cassert>
#include <vector>

inline int solve(int n, const std::vector<std::array<int, 2>> &es) {
  assert(n <= 20);
  std::vector<unsigned> adj(n, 0);
  for (const auto &e : es) {
    const int u = e[0], v = e[1];
    assert(0 <= u && u < n && 0 <= v && v < n);
    if (u == v) continue;
    adj[u] |= 1u << v;
    adj[v] |= 1u << u;
  }
  std::vector<int> deg(n);
  for (int v = 0; v < n; ++v) deg[v] = __builtin_popcount(adj[v]);
  const unsigned lim = 1u << n;
  std::vector<int> cut(lim, 0);
  int best = 0;
  for (unsigned s = 1; s < lim; ++s) {
    const int v = __builtin_ctz(s);
    const unsigned rest = s ^ (1u << v);
    // rest のカットに v を足すと、v から rest へ向かう辺 popcount(adj[v] & rest) 本が
    // またがなくなり、逆に v から rest の外へ向かう辺 deg[v] - popcount(adj[v] & rest) 本がまたがる。
    cut[s] = cut[rest] + deg[v] - 2 * __builtin_popcount(adj[v] & rest);
    if (cut[s] > best) best = cut[s];
  }
  return best;
}
