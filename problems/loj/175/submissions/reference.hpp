#pragma once
#include <array>
#include <vector>
// 比べ相手の参照実装。ライブラリは読まない。3 乗の剰余根を、次の 3 つに分けて求める。
//   p - 1 が 3 で割れない (p = 3 もここ): 3 は p - 1 と互いに素なので x = a^{3^{-1}}。
//   p ≡ 1 (mod 3): p - 1 = 3^s q と分ける。a が立方剰余でなければ解なし。立方非剰余 b から
//   位数 3^s の元 z = b^q を作り、a^q の 3^s の部分の立方根 w を、位数 3 の元 zeta = z^{3^{s-1}}
//   を使って桁ごとに取り出す (1 桁は 3 回の 3 乗の繰り返しで決まる)。q > 1 のときは
//   e = 3^{-1} (mod q)、t = (3e - 1)/q として x = a^e w^{-t}。
namespace loj175_ref {
using u64 = unsigned long long;
using u128 = unsigned __int128;

inline u64 mul_mod(u64 a, u64 b, u64 m) { return (u128)a * b % m; }

inline u64 pow_mod(u64 a, u64 e, u64 m) {
  u64 r = 1 % m;
  for (a %= m; e; e >>= 1) {
    if (e & 1) r = mul_mod(r, a, m);
    a = mul_mod(a, a, m);
  }
  return r;
}

// a の m を法とする逆元。a と m は互いに素で、m >= 2。
inline u64 inv_mod(u64 a, u64 m) {
  long long r0 = (long long)(a % m), r1 = (long long)m, s0 = 1, s1 = 0;
  while (r1) {
    const long long q = r0 / r1, r2 = r0 - q * r1, s2 = s0 - q * s1;
    r0 = r1, r1 = r2, s0 = s1, s1 = s2;
  }
  s0 %= (long long)m;
  return (u64)(s0 < 0 ? s0 + (long long)m : s0);
}

inline u64 cube(u64 x, u64 p) { return mul_mod(mul_mod(x, x, p), x, p); }

// h = z^{3v} のとき w = z^v を返す。z の位数は 3^s。
inline u64 sylow_cube_root(u64 h, u64 z, int s, u64 p) {
  u64 zeta = z;
  for (int i = 0; i < s - 1; ++i) zeta = cube(zeta, p);  // zeta = z^{3^{s-1}} (位数 3)
  u64 g[20], ginv[20];
  g[0] = z, ginv[0] = inv_mod(z, p);
  for (int j = 1; j < s; ++j) g[j] = cube(g[j - 1], p), ginv[j] = cube(ginv[j - 1], p);
  u64 w = 1, hj = h;
  for (int j = 0; j <= s - 2; ++j) {
    u64 gamma = hj;
    for (int k = 0; k < s - 2 - j; ++k) gamma = cube(gamma, p);
    const int digit = gamma == 1 ? 0 : (gamma == zeta ? 1 : 2);
    if (digit) {
      w = mul_mod(w, g[j], p);
      hj = mul_mod(hj, ginv[j + 1], p);
      if (digit == 2) w = mul_mod(w, g[j], p), hj = mul_mod(hj, ginv[j + 1], p);
    }
  }
  return w;
}

// x^3 ≡ a (mod p) の解を 1 つ返す。無ければ ~0ull。p は奇素数。
inline u64 cube_root(u64 a, u64 p) {
  a %= p;
  if (p == 2) return a;
  if (a == 0) return 0;
  if ((p - 1) % 3 != 0) return pow_mod(a, inv_mod(3, p - 1), p);  // x^3 = a^{1 + t(p-1)} = a
  if (pow_mod(a, (p - 1) / 3, p) != 1) return ~0ull;
  u64 q = p - 1;
  int s = 0;
  while (q % 3 == 0) q /= 3, ++s;
  u64 b = 2;
  while (pow_mod(b, (p - 1) / 3, p) == 1) ++b;
  const u64 z = pow_mod(b, q, p);
  if (q == 1) return sylow_cube_root(a, z, s, p);
  const u64 e = inv_mod(3, q);
  const u64 t = (u64)((3 * (u128)e - 1) / q);  // t は 0、1、2
  const u64 y = pow_mod(a, e, p);
  const u64 w = sylow_cube_root(pow_mod(a, q, p), z, s, p);
  if (t == 0) return y;
  const u64 wi = inv_mod(w, p);
  return t == 1 ? mul_mod(y, wi, p) : mul_mod(y, mul_mod(wi, wi, p), p);
}
}

// 各 (a, p) について、x^3 ≡ a (mod p) の解を 1 つ。無ければ -1。
inline std::vector<long long> run(const std::vector<std::array<unsigned long long, 2>>& qs) {
  std::vector<long long> r;
  r.reserve(qs.size());
  for (const auto& e : qs) {
    const loj175_ref::u64 x = loj175_ref::cube_root(e[0], e[1]);
    r.push_back(x == ~0ull ? -1 : (long long)x);
  }
  return r;
}
