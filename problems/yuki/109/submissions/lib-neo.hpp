#pragma once
#include <array>
#include <utility>
#include <vector>
#include "neo/algo/compute/nt/factorize.hpp"
#include "neo/base/core/nt/chinese_remainder.hpp"
#include "neo/base/core/nt/inv_gcd.hpp"

// N! mod M (M は合成数でもよい)。M の素数べき q = p^e ごとに N! mod q を出して、
// NeoLibrary の chinese_remainder で束ねる。素数べきの階乗はライブラリに口が無いので、
// この提出の中で書く。
namespace yuki109_neolib {
using u64 = unsigned long long;
using u128 = unsigned __int128;

inline u64 pow_mod(u64 a, u64 e, u64 m) {
  u64 r = 1 % m;
  for (a %= m; e; e >>= 1) {
    if (e & 1) r = (u64)(u128(r) * a % m);
    a = (u64)(u128(a) * a % m);
  }
  return r;
}

// n! mod p^e (n < p^e)。p の指数は Legendre の式で出し、p を除いた積 U(n) は、
// 法 p^e の単元の全積 G を「n+1 から p^e-1 までの単元の積」で割って出す。
// 問題の制約で p^e <= M <= N + 10^5 かつ N < p^e なので、この尾部は高々 10^5 項。
inline u64 factorial_mod_prime_power(u64 n, u64 p, int e) {
  u64 q = 1;
  for (int i = 0; i < e; ++i) q *= p;
  if (n >= q) return 0;  // N! に q がそのまま因数として入る
  u64 v = 0;             // v_p(n!)
  for (u64 d = p; d <= n; d *= p) {
    v += n / d;
    if (d > n / p) break;
  }
  u64 tail = 1 % q;
  for (u64 i = n + 1; i < q; ++i)
    if (i % p) tail = (u64)(u128(tail) * i % q);
  // 法 p^e の単元の全積。奇数の素数べきと 2、4 では -1、2^e (e >= 3) では 1。
  const u64 g = (p == 2 && e >= 3) ? 1 : q - 1;
  const u64 u = (u64)(u128(g) * inv_mod(tail, q) % q);
  return (u64)(u128(pow_mod(p, v, q)) * u % q);
}

inline u64 solve(u64 n, u64 m) {
  if (m == 1) return 0;
  const auto fac = factorize_pairs(m);
  std::vector<u64> r, mods;
  r.reserve(fac.size()), mods.reserve(fac.size());
  for (auto [p, e] : fac) {
    u64 q = 1;
    for (int i = 0; i < e; ++i) q *= p;
    mods.push_back(q);
    r.push_back(factorial_mod_prime_power(n, p, e));
  }
  const auto res = chinese_remainder(r.data(), mods.data(), (int)r.size());
  return res ? res->first : 0;  // 法は互いに素なので解は必ずある
}
}  // namespace yuki109_neolib

inline std::vector<unsigned long long> run(const std::vector<std::array<unsigned long long, 2>>& qs) {
  std::vector<unsigned long long> out;
  out.reserve(qs.size());
  for (const auto& e : qs) out.push_back(yuki109_neolib::solve(e[0], e[1]));
  return out;
}
