#pragma once
#include <vector>
#include "neo/base/core/nt/quotient.hpp"
// NeoLibrary の enumerate_quotients で ⌊n/i⌋ が同じ区間をまとめ、
// Σ_{x<=n} x⌊n/x⌋ = Σ_{区間 (l, r], 商 q} q·(T(r) - T(l)) を出す O(√n)。
// n < 2^53 (12148001999 < 2^53) なので、enumerate_quotients の前提を満たす。
namespace afs2_quot {
using u64 = unsigned long long;
using u128 = unsigned __int128;
[[gnu::always_inline]] inline u128 tri(u64 a) { return (u128)a * (a + 1) / 2; }
inline u128 sigma_sum(u64 n) {
  u128 s = 0;
  for (auto [q, l, r] : enumerate_quotients(n)) s += (u128)q * (tri(r) - tri(l));
  return s;
}
}
inline std::vector<unsigned __int128> run(const std::vector<unsigned long long> &ns) {
  std::vector<unsigned __int128> r(ns.size());
  for (std::size_t i = 0; i < ns.size(); ++i)
    r[i] = afs2_quot::sigma_sum(ns[i]) - afs2_quot::tri(ns[i]);
  return r;
}
