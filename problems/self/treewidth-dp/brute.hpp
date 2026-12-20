#pragma once
// pj testdata crosscheck の愚直解。
// 小さいグラフ (n <= 12) だけを想定し、独立集合の数は頂点のすべての部分集合、色の塗り分けの数は色の
// すべての割り当て (c^n 通り) を全探索して数える。木分解は使わない。
#include <array>
#include <cassert>
#include <cstdint>
#include <utility>
#include <vector>

inline std::pair<int, int> solve(int n, const std::vector<std::array<int, 2>> &es, int c,
                                 const std::vector<int> &, const std::vector<int> &,
                                 const std::vector<std::array<int, 2>> &) {
  constexpr long long MOD = 998244353;
  assert(0 <= n && n <= 12);
  assert(c >= 1);
  std::vector<unsigned> adj(n, 0);
  for (const auto &e : es) {
    const int u = e[0], v = e[1];
    assert(0 <= u && u < n && 0 <= v && v < n);
    if (u == v) continue;
    adj[u] |= 1u << v;
    adj[v] |= 1u << u;
  }
  // 独立集合: すべての部分集合を見て、中の辺が無いものを数える。
  long long ind = 0;
  for (unsigned mask = 0; mask < (1u << n); ++mask) {
    bool ok = true;
    for (int v = 0; v < n && ok; ++v)
      if ((mask >> v) & 1u)
        if (adj[v] & mask) ok = false;
    if (ok) ++ind;
  }
  // 塗り分け: すべての色の割り当てを見て、辺の両端が同じ色でないものを数える。
  unsigned long long total = 1;
  for (int i = 0; i < n; ++i) total *= (unsigned long long)c;
  std::vector<int> color(n);
  long long col = 0;
  for (unsigned long long code = 0; code < total; ++code) {
    unsigned long long x = code;
    for (int v = 0; v < n; ++v) {
      color[v] = (int)(x % (unsigned long long)c);
      x /= (unsigned long long)c;
    }
    bool ok = true;
    for (const auto &e : es) {
      const int u = e[0], v = e[1];
      if (u == v) continue;
      if (color[u] == color[v]) {
        ok = false;
        break;
      }
    }
    if (ok) ++col;
  }
  return {(int)(ind % MOD), (int)(col % MOD)};
}
