#pragma once
#include "neo/base/core/nt/quotient.hpp"

// NeoLibrary の quotient.hpp を使う提出。
//   A = Σ_{i=1}^{n} (n mod i)、B = Σ_{j=1}^{m} (m mod j)、L = min(n, m)、
//   C = Σ_{i=1}^{L} (n mod i)(m mod i) とおくと、i != j の対の和は A B - C。
// A と B は for_each_quotient(x) の区間ごとに x Σi - Σ i²⌊x/i⌋ を足し、C は
// for_each_quotient(n, m) が渡す、⌊n/i⌋ と ⌊m/i⌋ が両方変わらない区間 (1 から L までを
// 隙間なく覆う) ごとに (n - i⌊n/i⌋)(m - i⌊m/i⌋) を i の 2 次式としてまとめて足す。
namespace luogu_p2260_lib {
using u64 = unsigned long long;
using u128 = unsigned __int128;
constexpr u64 MOD = 19940417;
constexpr u64 INV2 = (MOD + 1) / 2;  // 2 * 9970209 = MOD + 1
constexpr u64 INV6 = 3323403;        // 6 * 3323403 = MOD + 1

inline u64 mul(u64 a, u64 b) { return (u64)((u128)a * b % MOD); }

// Σ_{i=l}^{r} i を MOD で割った余り (l <= r)
inline u64 sum_i(u64 l, u64 r) {
  const u64 cnt = r - l + 1;
  return mul(mul((l + r) % MOD, cnt % MOD), INV2);
}

// Σ_{i=1}^{x} i^2 を MOD で割った余り
inline u64 sum_i2(u64 x) {
  if (!x) return 0;
  const u64 a = x % MOD, b = (x + 1) % MOD;
  const u64 c = (2 * (x % MOD) % MOD + 1) % MOD;
  return mul(mul(a, b), mul(c, INV6));
}

// Σ_{i=1}^{x} (x mod i) = x² - Σ_{i=1}^{x} i⌊x/i⌋
inline u64 sum_rem(u64 x) {
  u64 s = 0;
  for_each_quotient(x, [&](u64 q, u64 l, u64 r) {
    s = (s + mul(q % MOD, sum_i(l + 1, r))) % MOD;
  });
  return (mul(x % MOD, x % MOD) + MOD - s) % MOD;
}

// Σ_{i=1}^{L} (n mod i)(m mod i)
inline u64 cross_rem(u64 n, u64 m) {
  u64 c = 0;
  for_each_quotient(n, m, [&](u64 qn, u64 qm, u64 l, u64 r) {
    const u64 len = r - l;
    const u64 s2 = (sum_i2(r) + MOD - sum_i2(l)) % MOD;
    u64 term = mul(mul(n % MOD, m % MOD), len % MOD);
    const u64 coef = (mul(n % MOD, qm % MOD) + mul(m % MOD, qn % MOD)) % MOD;
    term = (term + MOD - mul(coef, sum_i(l + 1, r))) % MOD;
    term = (term + mul(mul(qn % MOD, qm % MOD), s2)) % MOD;
    c = (c + term) % MOD;
  });
  return c;
}
}  // namespace luogu_p2260_lib

inline unsigned long long run(unsigned long long n, unsigned long long m) {
  using namespace luogu_p2260_lib;
  const u64 a = sum_rem(n), b = sum_rem(m);
  const u64 c = cross_rem(n, m);
  return (mul(a, b) + MOD - c) % MOD;
}
