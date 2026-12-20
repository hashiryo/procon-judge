#pragma once
// pj testdata crosscheck の愚直解。大きさ k 以下の hitting set を、頂点の部分集合の全探索で探す。
// 小さい入力 (seed 1000 以上、n <= 16) だけを想定する。
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

inline std::optional<std::vector<int>> solve(int n, const std::vector<std::vector<int>> &sets, int k) {
  assert(0 <= n && n <= 16);
  if (k < 0) return std::nullopt;
  std::vector<std::uint32_t> emask;
  emask.reserve(sets.size());
  for (const auto &e : sets) {
    std::uint32_t m = 0;
    for (int v : e) {
      assert(0 <= v && v < n);
      m |= std::uint32_t(1) << v;
    }
    if (m == 0) return std::nullopt;
    emask.push_back(m);
  }
  const std::uint32_t lim = std::uint32_t(1) << n;
  for (std::uint32_t mask = 0; mask < lim; ++mask) {
    if (__builtin_popcount(mask) > k) continue;
    bool ok = true;
    for (const std::uint32_t em : emask)
      if ((mask & em) == 0) {
        ok = false;
        break;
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
