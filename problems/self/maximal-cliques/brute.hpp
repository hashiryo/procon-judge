#pragma once
// pj testdata crosscheck の愚直解。空でないすべての頂点の部分集合を見て、クリークかつ極大なものを
// 返す。小さい入力 (seed 1000 以上、n <= 16) だけを想定する。
#include <array>
#include <cassert>
#include <vector>

inline std::vector<std::vector<int>> solve(int n, const std::vector<std::array<int, 2>> &es) {
  assert(n <= 20);
  std::vector<unsigned> adj(n, 0);
  for (const auto &e : es) {
    const int u = e[0], v = e[1];
    assert(0 <= u && u < n && 0 <= v && v < n);
    if (u == v) continue;
    adj[u] |= 1u << v;
    adj[v] |= 1u << u;
  }
  std::vector<std::vector<int>> out;
  for (unsigned s = 1; s < (1u << n); ++s) {
    bool ok = true;
    for (int v = 0; v < n && ok; ++v)
      if (s >> v & 1) {
        if (((s & ~(1u << v)) & ~adj[v]) != 0) ok = false;
      }
    if (!ok) continue;
    // 極大であること: s の外の頂点で、s のすべてと隣り合うものが無い。
    bool maximal = true;
    for (int w = 0; w < n && maximal; ++w)
      if (!(s >> w & 1)) {
        if ((s & ~adj[w]) == 0) maximal = false;
      }
    if (!maximal) continue;
    std::vector<int> c;
    for (int v = 0; v < n; ++v)
      if (s >> v & 1) c.push_back(v);
    out.push_back(c);
  }
  return out;
}
