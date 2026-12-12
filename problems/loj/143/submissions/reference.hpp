#pragma once
#include <vector>
// 比べ相手の参照実装。ライブラリは読まない。底を 7 個の固定値にした Miller-Rabin で、
// 2^64 未満に反例が無いことが知られている (Jim Sinclair が確かめた、
// 2, 325, 9375, 28178, 450775, 9780504, 1795265022)。
namespace loj143_ref {
using u64 = unsigned long long;
using u128 = unsigned __int128;

inline u64 mul_mod(u64 a, u64 b, u64 m) { return (u128)a * b % m; }

inline bool is_prime(u64 n) {
  if (n < 2) return false;
  for (u64 p : {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37}) {
    if (n % p == 0) return n == p;
  }
  u64 d = n - 1;
  int s = 0;
  while ((d & 1) == 0) d >>= 1, ++s;
  for (u64 a : {2, 325, 9375, 28178, 450775, 9780504, 1795265022}) {
    u64 x = 1 % n, b = a % n;
    for (u64 e = d; e; e >>= 1, b = mul_mod(b, b, n))
      if (e & 1) x = mul_mod(x, b, n);
    if (x == 0 || x == 1 || x == n - 1) continue;
    bool ok = false;
    for (int r = 1; r < s && !ok; ++r) {
      x = mul_mod(x, x, n);
      ok = x == n - 1;
    }
    if (!ok) return false;
  }
  return true;
}
}

// 各 x が素数なら 1、そうでなければ 0。
inline std::vector<unsigned long long> run(const std::vector<unsigned long long>& xs) {
  std::vector<unsigned long long> r;
  r.reserve(xs.size());
  for (auto x : xs) r.push_back(loj143_ref::is_prime(x) ? 1 : 0);
  return r;
}
