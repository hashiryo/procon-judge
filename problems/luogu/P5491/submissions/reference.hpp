#pragma once
#include <algorithm>
#include <array>
#include <vector>
// 比べ相手の参照実装。ライブラリは読まない。Tonelli-Shanks を素直に書いたもの。
// p ≡ 3 (mod 4) は n^{(p+1)/4} の道、p ≡ 1 (mod 4) は 2 の指数 s と非剰余 z を使う道。
// 返すのは小さい方の解 (p が奇数なので、解が 0 でなければ 2 つの解は x と p - x)。
namespace p5491_ref {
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

// x^2 ≡ n (mod p) の小さい方の解。無ければ -1。p は奇素数。
inline long long sqrt_mod(u64 n, u64 p) {
  n %= p;
  if (n == 0) return 0;
  if (pow_mod(n, (p - 1) / 2, p) != 1) return -1;
  if (p % 4 == 3) {
    const u64 x = pow_mod(n, (p + 1) / 4, p);
    return (long long)(x < p - x ? x : p - x);
  }
  u64 q = p - 1;
  int s = 0;
  while ((q & 1) == 0) q >>= 1, ++s;
  u64 z = 2;
  while (pow_mod(z, (p - 1) / 2, p) != p - 1) ++z;
  int m = s;
  u64 c = pow_mod(z, q, p), t = pow_mod(n, q, p), x = pow_mod(n, (q + 1) / 2, p);
  while (t != 1) {
    int i = 0;
    for (u64 u = t; u != 1; u = mul_mod(u, u, p)) ++i;
    u64 b = c;
    for (int j = 0; j < m - i - 1; ++j) b = mul_mod(b, b, p);
    m = i, c = mul_mod(b, b, p), t = mul_mod(t, c, p), x = mul_mod(x, b, p);
  }
  return (long long)(x < p - x ? x : p - x);
}
}

inline std::vector<long long> run(const std::vector<std::array<unsigned long long, 2>>& qs) {
  std::vector<long long> r;
  r.reserve(qs.size());
  for (const auto& e : qs) r.push_back(p5491_ref::sqrt_mod(e[0], e[1]));
  return r;
}
