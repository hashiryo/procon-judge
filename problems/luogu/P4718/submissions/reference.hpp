#pragma once
#include <algorithm>
#include <vector>
// 比べ相手の参照実装。ライブラリは読まない。Miller-Rabin (底を 12 個固定) で素数を判定し、
// Pollard rho (Brent、1 本の列、c を 1 から替える) で合成数の因数を 1 つ見つけて再帰する。
// NeoLibrary の版 (Baillie-PSW と ECM 込みの分解) とは別の算法。
namespace p4718_ref {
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

// n < 2^64。底は 2 から 37 までの 12 個の素数で、Sorenson と Webster により
// 3.19×10^23 未満に反例が無いことが知られている。この問題の入力 (2^64 未満) には十分。
inline bool is_prime(u64 n) {
  if (n < 2) return false;
  for (u64 p : {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37}) {
    if (n % p == 0) return n == p;
  }
  u64 d = n - 1;
  int s = 0;
  while ((d & 1) == 0) d >>= 1, ++s;
  for (u64 a : {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37}) {
    u64 x = pow_mod(a, d, n);
    if (x == 1 || x == n - 1) continue;
    bool ok = false;
    for (int r = 1; r < s && !ok; ++r) {
      x = mul_mod(x, x, n);
      ok = x == n - 1;
    }
    if (!ok) return false;
  }
  return true;
}

inline u64 gcd_u64(u64 a, u64 b) {
  while (b) {
    const u64 t = a % b;
    a = b, b = t;
  }
  return a;
}

// Brent の rho。c = 1, 2, 3, ... の順に試し、自明でない因数を 1 つ返す。
inline u64 find_factor(u64 n) {
  if ((n & 1) == 0) return 2;
  for (u64 c = 1;; ++c) {
    u64 x = 2, y = 2, ys = 2, q = 1;
    u64 g = 1;
    for (u64 r = 1; g == 1; r <<= 1) {
      x = y;
      for (u64 i = 0; i < r; ++i) y = (mul_mod(y, y, n) + c) % n;
      for (u64 k = 0; k < r && g == 1; k += 128) {
        ys = y;
        const u64 take = r - k < 128 ? r - k : 128;
        for (u64 i = 0; i < take; ++i) {
          y = (mul_mod(y, y, n) + c) % n;
          q = mul_mod(q, x > y ? x - y : y - x, n);
        }
        g = gcd_u64(q, n);
      }
    }
    if (g == n) {
      // まとめて取った積が n ごと割れたので、1 段ずつやり直す。
      do {
        ys = (mul_mod(ys, ys, n) + c) % n;
        g = gcd_u64(x > ys ? x - ys : ys - x, n);
      } while (g == 1);
    }
    if (g != n) return g;
  }
}

inline void factor(u64 n, std::vector<u64>& out) {
  if (n == 1) return;
  if (is_prime(n)) {
    out.push_back(n);
    return;
  }
  const u64 d = find_factor(n);
  factor(d, out), factor(n / d, out);
}
}

// 各 n について、素数なら 0、そうでなければ最大の素因数。
inline std::vector<unsigned long long> run(const std::vector<unsigned long long>& ns) {
  std::vector<unsigned long long> r;
  r.reserve(ns.size());
  for (auto n : ns) {
    if (p4718_ref::is_prime(n)) {
      r.push_back(0);
      continue;
    }
    std::vector<unsigned long long> f;
    p4718_ref::factor(n, f);
    r.push_back(*std::max_element(f.begin(), f.end()));
  }
  return r;
}
