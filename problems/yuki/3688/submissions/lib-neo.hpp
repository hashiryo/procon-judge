#pragma once
#include <cstddef>
#include <tuple>
#include <vector>

#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/multiplicative_table.hpp"
#include "neo/base/core/nt/quotient.hpp"

// NeoLibrary の multiplicative_table で h(d) = d Σ_{e|d} e μ(e) の表を作り、quotient.hpp の
// enumerate_quotients(n, m) が返す、⌊n/d⌋ と ⌊m/d⌋ が変わらない区間ごとに足す提出。
// h は乗法的で、h(p^e) = p^e (1 - p)。lcm(a, b) = Σ_{d | gcd(a, b)} h(d)(a/d)(b/d) なので、総和は
// Σ_d h(d) T(⌊n/d⌋) T(⌊m/d⌋) になる (T(x) = x(x+1)/2、値は 998244353 で計算する)。
inline unsigned long long run(unsigned long long n, unsigned long long m) {
  using Mint = ZMod<998244353>;
  using u64 = unsigned long long;
  const u64 L = n < m ? n : m;

  std::vector<Mint> h = multiplicative_table<Mint>(
      (int)L, [](int p, int e) { return Mint(p).pow((u64)e) * Mint(1 - p); });
  for (u64 i = 1; i <= L; ++i) h[i] += h[i - 1];

  const Mint inv2 = Mint(2).inv();
  const auto tri = [&](u64 x) { return Mint(x) * Mint(x + 1) * inv2; };

  Mint ans = 0;
  for (const auto &[qn, qm, l, r] : enumerate_quotients(n, m))
    ans += (h[r] - h[l]) * tri(qn) * tri(qm);
  return ans.val();
}
