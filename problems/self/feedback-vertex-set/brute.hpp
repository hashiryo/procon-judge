#pragma once
// pj testdata crosscheck の愚直解。大きさ k 以下の feedback vertex set を、頂点の部分集合の全探索で探す。
// 小さい入力 (seed 1000 以上、n <= 14) だけを想定する。自己ループは無視し、多重辺は 1 本として扱う。
#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

inline std::optional<std::vector<int>> solve(int n, const std::vector<std::array<int, 2>> &es, int k) {
  assert(0 <= n && n <= 16);
  if (k < 0) return std::nullopt;
  std::vector<std::pair<int, int>> uv;
  uv.reserve(es.size());
  for (const auto &e : es) {
    int u = e[0], v = e[1];
    assert(0 <= u && u < n && 0 <= v && v < n);
    if (u == v) continue;
    if (u > v) std::swap(u, v);
    uv.push_back({u, v});
  }
  std::sort(uv.begin(), uv.end());
  uv.erase(std::unique(uv.begin(), uv.end()), uv.end());
  if (uv.empty()) return std::vector<int>{};
  std::vector<int> par(n);
  const std::uint32_t lim = std::uint32_t(1) << n;
  for (std::uint32_t mask = 0; mask < lim; ++mask) {
    if (__builtin_popcount(mask) > k) continue;
    for (int v = 0; v < n; ++v) par[v] = v;
    auto find = [&](int x) {
      while (par[x] != x) x = par[x] = par[par[x]];
      return x;
    };
    bool ok = true;
    for (const auto &e : uv) {
      const int u = e.first, v = e.second;
      if (((mask >> u) & 1) || ((mask >> v) & 1)) continue;
      const int a = find(u), b = find(v);
      if (a == b) {
        ok = false;
        break;
      }
      par[a] = b;
    }
    if (ok) {
      std::vector<int> res;
      for (int v = 0; v < n; ++v)
        if ((mask >> v) & 1) res.push_back(v);
      return res;
    }
  }
  return std::nullopt;
}
