#pragma once
#include <cmath>
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。ライブラリは読まない。
//
// Σ_{i,j<=n} i j gcd(i,j) = Σ_{d<=n} φ(d) d^2 T(⌊n/d⌋)^2   (T(x) = x(x+1)/2)
// を使う。gcd(i,j) = Σ_{d|i, d|j} φ(d) を代入して Σ を入れ替えると出る。
// φ(d)d² の累積和 F は、(φ·id²) * id² = id³ から
//   A3(x) = Σ_{m<=x} m² F(⌊x/m⌋)    (A3(x) = Σ_{i<=x} i³)
// なので、F(x) = A3(x) - Σ_{m=2}^{x} m² F(⌊x/m⌋) を商の区間で回す (Du Jiao sieve)。
// B = n^{2/3} までは篩で F を作り、x > B は ⌊n/j⌋ の位置に覚える。
namespace p3768_ref {
using u64 = unsigned long long;
using u128 = unsigned __int128;

struct Solver {
  u64 n, mod, B;
  std::vector<u32> pref;  // F(0..B)
  std::vector<u64> memo;  // F(⌊n/j⌋)、未計算は ~0ull

  Solver(u64 n_, u64 mod_) : n(n_), mod(mod_) {
    u64 b = (u64)std::cbrt((double)n * (double)n);
    while ((u128)(b + 1) * (b + 1) * (b + 1) <= (u128)n * n) ++b;  // b^3 <= n^2
    while (b > 0 && (u128)b * b * b > (u128)n * n) --b;
    if (b < 1) b = 1;
    if (b > n) b = n;
    B = b;
    // φ を篩って φ(d)d² の累積和を作る。
    std::vector<u32> phi(std::size_t(B) + 1);
    for (u32 i = 0; i <= B; ++i) phi[i] = i;
    for (u32 i = 2; i <= B; ++i)
      if (phi[i] == i)
        for (u32 j = i; j <= B; j += i) phi[j] -= phi[j] / i;
    pref.assign(std::size_t(B) + 1, 0);
    u64 acc = 0;
    for (u32 i = 1; i <= B; ++i) {
      const u64 sq = (u64)i * i;
      acc = (u64)((acc + (u128)phi[i] % mod * (sq % mod)) % mod);
      pref[i] = (u32)acc;
    }
    memo.assign(std::size_t(n / (B + 1) + 2), ~0ull);
  }
  u64 A3(u64 x) const {  // Σ_{i<=x} i³ = (x(x+1)/2)²
    const u128 t = (u128)x * (x + 1) / 2;
    const u64 tm = (u64)(t % mod);
    return (u64)((u128)tm * tm % mod);
  }
  u64 S2(u64 x) const {  // Σ_{i<=x} i²
    if (x == 0) return 0;
    const u128 t = (u128)x * (x + 1) * (2 * (u128)x + 1) / 6;
    return (u64)(t % mod);
  }
  u64 F(u64 x) {
    if (x <= B) return pref[x];
    u64 &m = memo[std::size_t(n / x)];
    if (m != ~0ull) return m;
    u64 res = A3(x);
    for (u64 l = 2, r; l <= x; l = r + 1) {
      const u64 q = x / l;
      r = x / q;
      const u64 s2 = (S2(r) + mod - S2(l - 1)) % mod;
      res = (u64)((res + mod - (u128)s2 * F(q) % mod) % mod);
    }
    return m = res;
  }
  u64 tri(u64 q) const {  // T(q) = q(q+1)/2
    const u128 t = (u128)q * (q + 1) / 2;
    return (u64)(t % mod);
  }
};
}  // namespace p3768_ref

inline unsigned long long run(unsigned long long mod, unsigned long long n) {
  using namespace p3768_ref;
  Solver s(n, mod);
  u64 ans = 0, prev = 0;
  for (u64 l = 1, r; l <= n; l = r + 1) {
    const u64 q = n / l;
    r = n / q;
    const u64 t = s.tri(q);
    const u64 w = (s.F(r) + mod - s.F(prev)) % mod;
    ans = (u64)((ans + (u128)t * t % mod * w) % mod);
    prev = r;
  }
  return ans;
}
