#pragma once
#include <algorithm>

// 期待出力を作る参照実装。
//   A = Σ_{i=1}^{n} (n mod i)、B = Σ_{j=1}^{m} (m mod j)、L = min(n, m)、
//   C = Σ_{i=1}^{L} (n mod i)(m mod i) とおくと、i != j の対の和は A B - C。
// A と B は Σ i⌊n/i⌋ を商の区間ごとにまとめ、C は ⌊n/i⌋ と ⌊m/i⌋ が両方変わらない区間ごとに
// (n - i⌊n/i⌋)(m - i⌊m/i⌋) = nm - (n⌊m/i⌋ + m⌊n/i⌋) i + ⌊n/i⌋⌊m/i⌋ i² を足す。
// すべて 19940417 で割った余りで計算する。2 と 6 は 19940417 と互いに素なので、その逆元を掛ける。
namespace luogu_p2260_internal {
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
  for (u64 l = 1, r; l <= x; l = r + 1) {
    const u64 q = x / l;
    r = x / q;
    s = (s + mul(q % MOD, sum_i(l, r))) % MOD;
  }
  return (mul(x % MOD, x % MOD) + MOD - s) % MOD;
}

// Σ_{i=1}^{L} (n mod i)(m mod i)
inline u64 cross_rem(u64 n, u64 m) {
  const u64 L = std::min(n, m);
  u64 c = 0;
  for (u64 l = 1, r; l <= L; l = r + 1) {
    const u64 qn = n / l, qm = m / l;
    r = std::min({n / qn, m / qm, L});
    const u64 len = r - l + 1;
    const u64 s2 = (sum_i2(r) + MOD - sum_i2(l - 1)) % MOD;
    u64 term = mul(mul(n % MOD, m % MOD), len % MOD);
    const u64 coef = (mul(n % MOD, qm % MOD) + mul(m % MOD, qn % MOD)) % MOD;
    term = (term + MOD - mul(coef, sum_i(l, r))) % MOD;
    term = (term + mul(mul(qn % MOD, qm % MOD), s2)) % MOD;
    c = (c + term) % MOD;
  }
  return c;
}
}  // namespace luogu_p2260_internal

inline unsigned long long run(unsigned long long n, unsigned long long m) {
  using namespace luogu_p2260_internal;
  const u64 a = sum_rem(n), b = sum_rem(m);
  const u64 c = cross_rem(n, m);
  return (mul(a, b) + MOD - c) % MOD;
}
