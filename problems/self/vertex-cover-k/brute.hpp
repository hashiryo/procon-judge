#pragma once
// pj testdata crosscheck の愚直解。大きさ k 以下の頂点被覆を、頂点の部分集合の全探索で探す。
// 小さい入力 (seed 1000 以上、n <= 20) だけを想定する。
#pragma once
#include <array>
#include <cassert>
#include <cstddef>
#include <optional>
#include <vector>

inline std::optional<std::vector<int>> solve(int n, const std::vector<std::array<int, 2>> &es, int k) {
  assert(0 <= n && n <= 20);
  std::vector<unsigned int> adj(n, 0);
  for (const auto &e : es) {
    const int u = e[0], v = e[1];
    assert(0 <= u && u < n && 0 <= v && v < n);
    if (u == v) continue;
    adj[u] |= 1u << v;
    adj[v] |= 1u << u;
  }
  const unsigned int full = (1u << n) - 1;
  // uni[mask] は mask の頂点の隣接の和。mask の補集合が独立なら (中の辺が無いなら)、mask は頂点被覆。
  std::vector<unsigned int> uni((std::size_t)1 << n, 0);
  for (unsigned int mask = 1; mask <= full; ++mask) {
    const unsigned int b = mask & (~mask + 1);
    const int v = __builtin_ctz(b);
    uni[mask] = uni[mask ^ b] | adj[v];
  }
  for (unsigned int mask = 0; mask <= full; ++mask) {
    if (__builtin_popcount(mask) > k) continue;
    const unsigned int rest = full ^ mask;
    if ((uni[rest] & rest) != 0) continue;
    std::vector<int> res;
    for (int v = 0; v < n; ++v)
      if ((mask >> v) & 1) res.push_back(v);
    return res;
  }
  return std::nullopt;
}
