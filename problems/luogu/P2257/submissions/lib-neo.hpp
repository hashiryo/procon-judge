#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

#include "neo/base/core/nt/enumerate_primes.hpp"
#include "neo/base/core/nt/multiplicative_table.hpp"
#include "neo/base/core/nt/quotient.hpp"

// NeoLibrary の mobius_table で μ の表を作る提出。f(e) = Σ_{p | e} μ(e/p) は、素数 p と
// 倍数 e = m p について f(e) += μ(m) で作る。f は乗法的ではない (f(p) = 1、f(p^2) = -1、
// f(p^e) = 0 (e >= 3) だが、f(12) = 1 で f(4) f(3) = -1 と合わない) ので、素数を並べて作る。
// Σ_{p 素数} [gcd(x, y) = p] = Σ_e f(e) ⌊N/e⌋ ⌊M/e⌋ を、quotient.hpp の
// for_each_quotient(N, M) が渡す、⌊N/e⌋ と ⌊M/e⌋ が両方変わらない区間ごとにまとめる。
inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns,
                                           const std::vector<unsigned long long> &ms) {
  using u64 = unsigned long long;
  using i64 = long long;
  u64 L = 1;
  for (auto v : ns) L = std::max(L, v);
  for (auto v : ms) L = std::max(L, v);

  const std::vector<int> mu = mobius_table<int>((int)L);
  std::vector<int> f(L + 1, 0);
  for (unsigned p : enumerate_primes((unsigned)L))
    for (u64 m = 1; m <= L / p; ++m) f[m * p] += mu[m];
  for (u64 i = 1; i <= L; ++i) f[i] += f[i - 1];

  std::vector<u64> res(ns.size());
  for (std::size_t t = 0; t < ns.size(); ++t) {
    const u64 N = ns[t], M = ms[t];
    i64 ans = 0;
    for_each_quotient(N, M, [&](u64 qn, u64 qm, u64 l, u64 r) {
      ans += (i64)(f[r] - f[l]) * (i64)(qn * qm);
    });
    res[t] = (u64)ans;
  }
  return res;
}
