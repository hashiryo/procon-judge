#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "neo/base/core/nt/multiplicative_table.hpp"

// NeoLibrary の mobius_table を 1 回だけ作り、問いの列で使い回す提出。
// n 以下の無平方数の個数は Q(n) = Σ_{d=1}^{⌊√n⌋} μ(d) ⌊n/d^2⌋ で、d <= n^{1/3} は
// 1 つずつ足し、その先は ⌊n/d^2⌋ が同じになる d の区間を μ の累積和の差でまとめる。
// squarefree.hpp の squarefree_count と同じ式を、篩だけ共有する形に書き直したもの。
namespace spoj_sqfree_batch_internal {
using u64 = unsigned long long;
using i64 = long long;

inline u64 isqrt(u64 n) {
  u64 r = (u64)std::sqrt((double)n);
  while (r > 0 && r > n / r) --r;
  while ((r + 1) <= n / (r + 1)) ++r;
  return r;
}

inline u64 icbrt(u64 n) {
  u64 r = (u64)std::cbrt((double)n);
  while (r > 0 && r * r * r > n) --r;
  while ((r + 1) * (r + 1) * (r + 1) <= n) ++r;
  return r;
}
}  // namespace spoj_sqfree_batch_internal

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  using namespace spoj_sqfree_batch_internal;
  u64 N = 0;
  for (auto n : ns) N = std::max(N, n);
  const u64 D = std::max<u64>(isqrt(N), 1);
  const std::vector<int> mu = mobius_table<int>((int)D);
  std::vector<int> M(D + 1, 0);
  for (u64 i = 1; i <= D; ++i) M[i] = M[i - 1] + mu[i];
  std::vector<u64> res;
  res.reserve(ns.size());
  for (auto n : ns) {
    if (!n) {
      res.push_back(0);
      continue;
    }
    const u64 R = isqrt(n), dn = std::min(D, R), d0 = std::min(dn, icbrt(n));
    i64 total = 0;
    for (u64 d = 1; d <= d0; ++d) total += (i64)mu[d] * (i64)(n / (d * d));
    for (u64 d = d0 + 1; d <= dn;) {
      const u64 v = n / (d * d), d2 = std::min(dn, isqrt(n / v));
      total += (i64)v * (i64)(M[d2] - M[d - 1]);
      d = d2 + 1;
    }
    res.push_back((u64)total);
  }
  return res;
}
