#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。ライブラリは読まない。
// 最大の x を M として、d = 1, 2, ..., M の倍数に 1 ずつ足し、cnt[x] = x の約数の個数を作る。
// O(M log M) で、M = 10^6 なら 1400 万回ほどの足し算になる。
inline std::vector<unsigned> run(const std::vector<unsigned> &xs) {
  unsigned m = 1;
  for (auto x : xs) m = std::max(m, x);
  std::vector<unsigned> cnt((std::size_t)m + 1, 0);
  for (unsigned d = 1; d <= m; ++d)
    for (unsigned v = d; v <= m; v += d) ++cnt[v];
  std::vector<unsigned> res;
  res.reserve(xs.size());
  for (auto x : xs) res.push_back(cnt[x]);
  return res;
}
