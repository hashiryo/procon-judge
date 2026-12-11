#pragma once
#include <vector>
#include "neo/algo/count/nt/sigma_sum.hpp"
// NeoLibrary の sigma_sum (neo/algo/count/nt/sigma_sum.hpp) で Σσ(n) = Σ_{i<=n} σ(i) を
// O(n^{1/3} log n) に出し、a[n] = Σ_{i<=n} s1(i) = Σσ(n) - T(n) を返す (T は三角数)。
// sigma_sum は 0 <= n < 2^63 を受ける。
namespace afs2_hull {
using u64 = unsigned long long;
using u128 = unsigned __int128;
[[gnu::always_inline]] inline u128 tri(u64 a) { return (u128)a * (a + 1) / 2; }
}
inline std::vector<unsigned __int128> run(const std::vector<unsigned long long> &ns) {
  std::vector<unsigned __int128> r(ns.size());
  for (std::size_t i = 0; i < ns.size(); ++i) r[i] = sigma_sum(ns[i]) - afs2_hull::tri(ns[i]);
  return r;
}
