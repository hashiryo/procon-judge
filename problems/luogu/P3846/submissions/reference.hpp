#pragma once
#include <cstdint>
#include <unordered_map>
// 期待出力を作る参照実装。p が素数のときの素直な baby-step giant-step を自己完結で書く。
// m = ceil(sqrt(p)) として b^j (0 <= j < m) の値と最小の j を表に入れ、i = 0..m で
// n b^{-i m} を引き、b^j に当たれば l = i m + j の候補にする。最小の候補を返す。
// どの l < p の解も i m + j (0 <= i <= m、0 <= j < m) の形で表せるので、これで最小が求まる。
namespace p3846_ref {
using u64 = unsigned long long;
using i64 = long long;
using u128 = unsigned __int128;

inline u64 mul_mod(u64 a, u64 b, u64 m) { return (u128)a * b % m; }

inline u64 pow_mod(u64 b, u64 e, u64 m) {
  u64 r = 1;
  for (; e; e >>= 1, b = mul_mod(b, b, m))
    if (e & 1) r = mul_mod(r, b, m);
  return r;
}
// p は素数で 2 <= b < p < 2^31、1 <= n < p。
inline i64 discrete_log_prime(u64 p, u64 b, u64 n) {
  u64 m = 1;
  while (m * m < p) ++m;  // m = ceil(sqrt(p))
  std::unordered_map<u64, i64> baby;
  baby.reserve(m * 2 + 16);
  u64 v = 1;
  for (u64 j = 0; j < m; ++j) {
    baby.emplace(v, (i64)j);
    v = mul_mod(v, b, p);
  }
  // b^{-m} = (b^{p-2})^m。p は素数なので b^{p-2} が逆元。
  const u64 bm_inv = pow_mod(pow_mod(b, p - 2, p), m, p);
  i64 best = -1;
  u64 cur = n % p;
  for (u64 i = 0; i <= m; ++i) {
    const auto it = baby.find(cur);
    if (it != baby.end()) {
      const i64 l = (i64)i * (i64)m + it->second;
      if (best < 0 || l < best) best = l;
    }
    cur = mul_mod(cur, bm_inv, p);
  }
  return best;
}
}
// b^l ≡ n (mod p) の最小の非負の l。無ければ -1。
inline long long run(unsigned long long p, unsigned long long b, unsigned long long n) {
  return p3846_ref::discrete_log_prime(p, b, n);
}
