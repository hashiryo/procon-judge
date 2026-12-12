#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

#include "neo/base/core/nt/multiplicative_table.hpp"

// NeoLibrary の multiplicative_table で、乗法的関数 d(p^e) = e + 1 の表を最大の x まで作る。
// 表の構築が計測区間の中に入るので、multiplicative_table の篩の速さがそのまま出る。
// d が乗法的なことは、小さい数で d(ab) = d(a) d(b) (a, b は互いに素) を確かめてある。
inline std::vector<unsigned> run(const std::vector<unsigned> &xs) {
  unsigned m = 1;
  for (auto x : xs) m = std::max(m, x);
  const std::vector<unsigned> d =
      multiplicative_table<unsigned>((int)m, [](int, int e) { return (unsigned)(e + 1); });
  std::vector<unsigned> res;
  res.reserve(xs.size());
  for (auto x : xs) res.push_back(d[x]);
  return res;
}
