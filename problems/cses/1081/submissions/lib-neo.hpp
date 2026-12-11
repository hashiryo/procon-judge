#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

#include "neo/base/core/nt/divisor_transform.hpp"

// NeoLibrary の multiple_zeta で cnt[d] = #{i | d は a_i を割る} を作り、
// 大きい d から順に cnt[d] >= 2 となる最初の d を返す。
inline unsigned long long run(const std::vector<unsigned int> &a) {
  unsigned M = 1;
  for (auto x : a) M = std::max(M, x);
  std::vector<int> cnt((std::size_t)M + 1, 0);
  for (auto x : a) ++cnt[x];
  multiple_zeta(cnt);

  for (unsigned d = M; d >= 1; --d)
    if (cnt[d] >= 2) return d;
  return 1;
}
