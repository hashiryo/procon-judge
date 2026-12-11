#pragma once
#include <cstddef>
#include <vector>

#include "neo/base/core/nt/DirichletSeries.hpp"
#include "neo/base/core/nt/mod64.hpp"
#include "neo/base/core/nt/quotient.hpp"

// NeoLibrary の DirichletSeries で φ(d)d² の累積和を作る提出。
//   Σ_{i,j<=n} i j gcd(i,j) = Σ_{d<=n} φ(d) d^2 T(⌊n/d⌋)^2   (T(x) = x(x+1)/2)
// で、φ·id² の級数は id³ = (φ·id²) * id² の商として作る (id³ の級数を id² で割る)。
// 法は問題ごとに決まるので、実行時に法を決める RuntimeMod64 を値の型にする。
namespace p3768_neo {
using u64 = unsigned long long;
using u128 = unsigned __int128;
using Mint = RuntimeMod64;
}  // namespace p3768_neo

inline unsigned long long run(unsigned long long mod, unsigned long long n) {
  using namespace p3768_neo;
  if (n == 0) return 0;
  Mint::set_mod(mod);
  const u64 m = Mint::mod();
  const auto tri_mod = [m](u64 q) -> u64 {
    const u128 t = (u128)q * (q + 1) / 2;
    return (u64)(t % m);
  };
  // id³ の級数 (累積和 = Σ_{i<=x} i³)。
  const DirichletSeries<Mint> s3(n, [m](u64 x) -> Mint {
    const u64 t = (u64)((u128)x * (x + 1) / 2 % m);
    return Mint((u64)((u128)t * t % m));
  });
  const DirichletSeries<Mint> s2 = get_Id2<Mint>(n);
  const DirichletSeries<Mint> f = s3 / s2;  // φ(d)d² の級数
  u64 ans = 0;
  for (const auto &[q, l, r] : enumerate_quotients(n)) {
    const u64 t = tri_mod(q);
    const u64 w = (f.sum(r).val() + m - f.sum(l).val()) % m;
    ans = (u64)((ans + (u128)t * t % m * w) % m);
  }
  return ans;
}
