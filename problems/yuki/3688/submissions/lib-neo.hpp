#pragma once
#include <cstddef>
#include <tuple>
#include <vector>

#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/multiplicative_table.hpp"
#include "neo/base/core/nt/quotient.hpp"

// NeoLibrary の multiplicative_table で h(d) = d Σ_{e|d} e μ(e) の表を作り、quotient.hpp の
// enumerate_quotients で ⌊N/d⌋ と ⌊M/d⌋ が変わらない区間を合成して足す提出。
// h は乗法的で、h(p^e) = p^e (1 - p)。lcm(a, b) = Σ_{d | gcd(a, b)} h(d)(a/d)(b/d) なので、総和は
// Σ_d h(d) T(⌊N/d⌋) T(⌊M/d⌋) になる (T(x) = x(x+1)/2、値は 998244353 で計算する)。
inline unsigned long long run(unsigned long long n, unsigned long long m) {
  using Mint = ZMod<998244353>;
  using u64 = unsigned long long;
  const u64 L = n < m ? n : m;

  std::vector<Mint> h = multiplicative_table<Mint>(
      (int)L, [](int p, int e) { return Mint(p).pow((u64)e) * Mint(1 - p); });
  for (u64 i = 1; i <= L; ++i) h[i] += h[i - 1];

  const Mint inv2 = Mint(2).inv();
  const auto tri = [&](u64 x) { return Mint(x) * Mint(x + 1) * inv2; };

  const auto qa = enumerate_quotients(n), qb = enumerate_quotients(m);
  Mint ans = 0;
  std::size_t ia = qa.size(), ib = qb.size();
  for (u64 d = 0; d < L;) {
    const auto &A = qa[ia - 1];
    const auto &B = qb[ib - 1];
    const u64 ra = std::get<2>(A), rb = std::get<2>(B);
    const u64 r = ra < rb ? ra : rb;
    ans += (h[r] - h[d]) * tri(std::get<0>(A)) * tri(std::get<0>(B));
    d = r;
    if (ra == r && ia > 0) --ia;
    if (rb == r && ib > 0) --ib;
  }
  return ans.val();
}
