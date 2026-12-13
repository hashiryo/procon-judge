#pragma once
#include <array>
#include <cstddef>
#include <utility>
#include <vector>

// 比べ相手の参照実装。ライブラリは読まない。素因数分解は試し割り (M <= 10^9 なので
// √M <= 31623)、合同式の併合と逆元は手書きの拡張ユークリッドで行う。
namespace yuki109_ref {
using u64 = unsigned long long;
using u128 = unsigned __int128;

inline u64 mul_mod(u64 a, u64 b, u64 m) { return (u64)(u128(a) * b % m); }

inline u64 pow_mod(u64 a, u64 e, u64 m) {
  u64 r = 1 % m;
  for (a %= m; e; e >>= 1) {
    if (e & 1) r = mul_mod(r, a, m);
    a = mul_mod(a, a, m);
  }
  return r;
}

// a x ≡ 1 (mod m)。gcd(a, m) = 1 のときだけ使う。
inline u64 inv_mod(u64 a, u64 m) {
  long long r0 = (long long)(a % m), r1 = (long long)m, s0 = 1, s1 = 0;
  while (r1) {
    const long long q = r0 / r1, r2 = r0 - q * r1, s2 = s0 - q * s1;
    r0 = r1, r1 = r2, s0 = s1, s1 = s2;
  }
  s0 %= (long long)m;
  return (u64)(s0 < 0 ? s0 + (long long)m : s0);
}

inline std::vector<std::pair<u64, int>> factor(u64 k) {
  std::vector<std::pair<u64, int>> r;
  for (u64 p = 2; p * p <= k; ++p) {
    if (k % p) continue;
    int e = 0;
    while (k % p == 0) k /= p, ++e;
    r.emplace_back(p, e);
  }
  if (k > 1) r.emplace_back(k, 1);
  return r;
}

// n! mod p^e。v_p(n!) >= e なら 0。そうでなければ n! = p^v × U(n)、
// U(n) = (p で割れない i <= n の積) × U(⌊n/p⌋) の再帰で求める。
// p で割れない i <= m の積は、m が法の前半なら 1 から m までを掛け、後半なら
// 単元の全積 (奇数と 2、4 では -1、2^e (e >= 3) では 1) を、尾部 m+1..p^e-1 の
// 単元の積の逆元に掛ける。
inline u64 unit_product(u64 m, u64 p, u64 q, u64 g) {
  if (2 * m <= q) {
    u64 r = 1;
    for (u64 i = 1; i <= m; ++i)
      if (i % p) r = mul_mod(r, i, q);
    return r;
  }
  u64 tail = 1;
  for (u64 i = m + 1; i < q; ++i)
    if (i % p) tail = mul_mod(tail, i, q);
  return mul_mod(g, inv_mod(tail, q), q);
}

inline u64 factorial_mod_prime_power(u64 n, u64 p, int e) {
  u64 q = 1;
  for (int i = 0; i < e; ++i) q *= p;
  u64 v = 0;
  for (u64 d = p; d <= n;) {
    v += n / d;
    if (d > n / p) break;
    d *= p;
  }
  if (v >= (u64)e) return 0;
  const u64 g = (p == 2 && e >= 3) ? 1 : q - 1;
  u64 u = 1;
  for (u64 m = n; m > 0; m /= p) u = mul_mod(u, unit_product(m, p, q, g), q);
  return mul_mod(pow_mod(p % q, v, q), u, q);
}

// 法が互いに素な合同式を 1 本ずつ併合する。
inline u64 crt(const std::vector<u64>& r, const std::vector<u64>& m) {
  u64 x = 0, mod = 1;
  for (std::size_t i = 0; i < r.size(); ++i) {
    const u64 d = (r[i] + m[i] - x % m[i]) % m[i];
    const u64 t = mul_mod(d, inv_mod(mod % m[i], m[i]), m[i]);
    x += mod * t;
    mod *= m[i];
  }
  return x;
}

inline u64 solve(u64 n, u64 m) {
  if (m == 1) return 0;
  const auto fac = factor(m);
  std::vector<u64> r, mods;
  for (auto [p, e] : fac) {
    u64 q = 1;
    for (int i = 0; i < e; ++i) q *= p;
    mods.push_back(q);
    r.push_back(factorial_mod_prime_power(n, p, e));
  }
  return crt(r, mods);
}
}  // namespace yuki109_ref

inline std::vector<unsigned long long> run(const std::vector<std::array<unsigned long long, 2>>& qs) {
  std::vector<unsigned long long> out;
  out.reserve(qs.size());
  for (const auto& e : qs) out.push_back(yuki109_ref::solve(e[0], e[1]));
  return out;
}
