#pragma once
#include <vector>
// NeoLibrary の kth_root と mobius_table を呼ぶ。x 以下の累乗数の個数を
//   1 - Σ_{j >= 2} μ(j) (⌊x^{1/j}⌋ - 1)
// で出し (1 は累乗数として別に数える)、K 番目の値まで二分探索する。K 番目の累乗数は K^2 以下。
#include "neo/algo/compute/nt/kth_root.hpp"
#include "neo/base/core/nt/multiplicative_table.hpp"

inline std::vector<unsigned long long> run(const std::vector<unsigned long long>& ks) {
  const auto mu = mobius_table<int>(63);
  int js[64], sg[64], nj = 0;
  for (int j = 2; j <= 63; ++j)
    if (mu[j]) js[nj] = j, sg[nj] = mu[j], ++nj;
  // x 以下の累乗数の個数 (1 も数える)。
  const auto count = [&](unsigned long long x) {
    unsigned long long c = 1;
    for (int i = 0; i < nj; ++i) {
      const unsigned long long d = kth_root(x, (unsigned)js[i]) - 1;
      if (sg[i] > 0) c -= d;
      else c += d;
    }
    return c;
  };
  std::vector<unsigned long long> r;
  r.reserve(ks.size());
  for (auto k : ks) {
    unsigned long long lo = 1, hi = k * k;  // count(hi) >= k
    while (lo < hi) {
      const unsigned long long mid = lo + (hi - lo) / 2;
      if (count(mid) >= k) hi = mid;
      else lo = mid + 1;
    }
    r.push_back(lo);
  }
  return r;
}
