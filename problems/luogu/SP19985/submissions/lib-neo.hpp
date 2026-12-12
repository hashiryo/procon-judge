#pragma once
#include <vector>

#include "neo/algo/count/nt/totient_sum.hpp"
#include "neo/base/core/nt/quotient.hpp"

// NeoLibrary の totient_sum_table で、Φ を ⌊N/d⌋ のすべての値の上に作る提出。
// G(N) = Σ_{d=1}^{N} d Φ(⌊N/d⌋) - N(N+1)/2 で、和は for_each_quotient で d の区間ごとにまとめる。
// Φ の篩 (累積和) は for_each_totient_sum_table が max N の 2×10^7 まで 1 回だけ作り、
// 問いごとの表を 1 つずつ渡すので、問いが多いケースでも篩を共有できる。
namespace luogu_sp19985_neo_internal {
using u64 = unsigned long long;
using u128 = unsigned __int128;

inline u128 tri(u64 n) { return (u128)n * (n + 1) / 2; }
}  // namespace luogu_sp19985_neo_internal

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  using namespace luogu_sp19985_neo_internal;
  std::vector<u64> res;
  res.reserve(ns.size());
  for_each_totient_sum_table(ns, [&](const CumSumQuotient<u128> &t) {
    const u64 n = t.N;
    if (!n) {
      res.push_back(0);
      return;
    }
    u128 g = 0;
    for_each_quotient(n, [&](u64 q, u64 l, u64 r) { g += t.sum(q) * (tri(r) - tri(l)); });
    g -= tri(n);
    res.push_back((u64)g);
  });
  return res;
}
