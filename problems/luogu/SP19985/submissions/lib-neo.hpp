#pragma once
#include <vector>

#include "neo/base/core/nt/DirichletSeries.hpp"
#include "neo/base/core/nt/quotient.hpp"

// NeoLibrary の DirichletSeries (get_phi) で、Φ を ⌊N/d⌋ のすべての値の上に作る提出。
// G(N) = Σ_{d=1}^{N} d Φ(⌊N/d⌋) - N(N+1)/2 で、和は for_each_quotient で d の区間ごとにまとめる。
// get_phi(n) は n の商の列 ⌊n/j⌋ の上に Φ を Θ(n^{2/3} log^{1/3} n) で作り、sum(q) で引ける
// (n = 2.35×10^11 で手元の M2 は 1.2 s ほど)。問いごとに 1 つ作る。
namespace luogu_sp19985_neo_internal {
using u64 = unsigned long long;
using u128 = unsigned __int128;

inline u128 tri(u64 n) { return (u128)n * (n + 1) / 2; }
}  // namespace luogu_sp19985_neo_internal

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  using namespace luogu_sp19985_neo_internal;
  std::vector<u64> res;
  res.reserve(ns.size());
  for (auto n : ns) {
    if (!n) {
      res.push_back(0);
      continue;
    }
    const auto phi = get_phi<u128>(n);
    u128 g = 0;
    for_each_quotient(n, [&](u64 q, u64 l, u64 r) { g += phi.sum(q) * (tri(r) - tri(l)); });
    g -= tri(n);
    res.push_back((u64)g);
  }
  return res;
}
