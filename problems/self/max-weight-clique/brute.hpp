#pragma once
// pj testdata crosscheck の愚直解。n <= 20 ほどの小さいグラフで、頂点のすべての部分集合を見て、
// クリークのうち重みの和が最大のものを返す。和が 0 のときは空の列を返す。
#include <array>
#include <cassert>
#include <vector>

inline std::vector<int> solve(int n, const std::vector<std::array<int, 2>> &es, const std::vector<long long> &w) {
  assert(n <= 20);
  std::vector<unsigned> adj(n, 0);
  for (const auto &e : es) {
    const int u = e[0], v = e[1];
    assert(0 <= u && u < n && 0 <= v && v < n);
    if (u == v) continue;
    adj[u] |= 1u << v;
    adj[v] |= 1u << u;
  }
  const unsigned lim = 1u << n;
  std::vector<unsigned char> ok(lim, 0);
  std::vector<long long> sum(lim, 0);
  ok[0] = 1;
  long long best = 0;
  unsigned best_s = 0;
  for (unsigned s = 1; s < lim; ++s) {
    const int v = __builtin_ctz(s);
    const unsigned rest = s & (s - 1);
    sum[s] = sum[rest] + w[v];
    ok[s] = ok[rest] && ((rest & ~adj[v]) == 0);
    if (ok[s] && sum[s] > best) best = sum[s], best_s = s;
  }
  std::vector<int> res;
  for (int v = 0; v < n; ++v)
    if (best_s >> v & 1) res.push_back(v);
  return res;
}
