#pragma once
#include <algorithm>
#include <vector>
#include "neo/base/core/nt/multiplicative_table.hpp"
// NeoLibrary の multiplicative_table で σ(p^e) = 1 + p + ... + p^e の表を作り、
// s1(k) = σ(k) - k の累積和を出す。
inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  unsigned long long m = 0;
  for (auto n : ns) m = std::max(m, n);
  const auto sigma = multiplicative_table<unsigned long long>((int)m, [](int p, int e) {
    unsigned long long s = 1, pe = 1;
    for (int i = 0; i < e; ++i) pe *= (unsigned long long)p, s += pe;
    return s;
  });
  std::vector<unsigned long long> a(m + 1, 0);
  for (unsigned long long k = 1; k <= m; ++k) a[k] = a[k - 1] + (sigma[k] - k);
  std::vector<unsigned long long> r(ns.size());
  for (std::size_t i = 0; i < ns.size(); ++i) r[i] = a[ns[i]];
  return r;
}
