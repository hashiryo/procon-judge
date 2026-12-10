#pragma once
#include <array>
#include <cstdint>
#include <numeric>
#include <unordered_map>
#include <vector>
// 期待出力を作る参照実装。素直な拡張 baby-step giant-step (exBSGS) を自己完結で書く。
// gcd(a, p) > 1 の間は、g = gcd(a, p) で a^x ≡ b (mod p) の両辺を割り、b が g で割れなければ
// 解が無い。k 回割ったあとは a^y ≡ b Π(a/g)^{-1} (mod p')、gcd(a, p') = 1 の BSGS に帰着し、
// 答えは y + k。BSGS は m = ceil(sqrt(p')) の baby-step の表と、n a^{-i m} の表引きで最小を出す。
namespace p4195_ref {
using u64 = unsigned long long;
using i64 = long long;
using u128 = unsigned __int128;

inline u64 mul_mod(u64 a, u64 b, u64 m) { return (u128)a * b % m; }

inline u64 pow_mod(u64 b, u64 e, u64 m) {
  u64 r = 1 % m;
  for (; e; e >>= 1, b = mul_mod(b, b, m))
    if (e & 1) r = mul_mod(r, b, m);
  return r;
}
// gcd(a, m) = 1 の a の逆元 (拡張 Euclid)。
inline u64 inv_mod(u64 a, u64 m) {
  i64 x = 1, y = 0, aa = (i64)(a % m), b = (i64)m;
  while (b) {
    const i64 t = aa / b;
    aa -= t * b, std::swap(aa, b);
    x -= t * y, std::swap(x, y);
  }
  x %= (i64)m;
  if (x < 0) x += (i64)m;
  return (u64)x;
}
// gcd(a, p) = 1、p >= 2 で a^x ≡ c (mod p) の最小の x (無ければ -1)。
inline i64 bsgs_coprime(u64 a, u64 c, u64 p) {
  u64 m = 1;
  while (m * m < p) ++m;
  std::unordered_map<u64, i64> baby;
  baby.reserve(m * 2 + 16);
  u64 v = 1;
  for (u64 j = 0; j < m; ++j) {
    baby.emplace(v, (i64)j);
    v = mul_mod(v, a, p);
  }
  const u64 am_inv = inv_mod(pow_mod(a, m, p), p);
  i64 best = -1;
  u64 cur = c % p;
  for (u64 i = 0; i <= m; ++i) {
    const auto it = baby.find(cur);
    if (it != baby.end()) {
      const i64 x = (i64)i * (i64)m + it->second;
      if (best < 0 || x < best) best = x;
    }
    cur = mul_mod(cur, am_inv, p);
  }
  return best;
}
// a^x ≡ b (mod p) の最小の x。無ければ -1。1 <= a, p, b。
inline i64 exbsgs(u64 a, u64 p, u64 b) {
  if (p == 1) return 0;
  a %= p, b %= p;
  if (b == 1) return 0;
  u64 k = 0, na = 1;  // na = Π (a / g_i) mod p
  for (u64 g = std::gcd(a, p); g > 1; g = std::gcd(a, p)) {
    if (b % g) return -1;
    p /= g, b /= g, ++k;
    na = mul_mod(na, a / g, p);
    if (na == b) return (i64)k;
  }
  if (p == 1) return (i64)k;
  const u64 c = mul_mod(b, inv_mod(na, p), p);
  const i64 y = bsgs_coprime(a, c, p);
  return y < 0 ? -1 : y + (i64)k;
}
}
// 提出と同じ口。各問い a^x ≡ b (mod p) の最小の非負の x、無ければ -1。
inline std::vector<long long> run(const std::vector<std::array<unsigned long long, 3>>& qs) {
  std::vector<long long> r;
  r.reserve(qs.size());
  for (const auto& q : qs) r.push_back(p4195_ref::exbsgs(q[0], q[1], q[2]));
  return r;
}
