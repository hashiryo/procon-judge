#pragma once
#include <algorithm>
#include <array>
#include <vector>
// NeoLibrary の primitive_root と factorize_pairs を呼ぶ。primitive_root は素数の法しか
// 受けないので、p^k と 2p^k への持ち上げは提出の側に書く (p - 1 乗が mod p^2 で 1 なら
// g + p に替え、2p^k では奇数にする)。そのあと g^a (gcd(a, φ(n)) = 1) を集めて並べる。
#include "neo/algo/compute/nt/factorize.hpp"
#include "neo/algo/compute/nt/primitive_root.hpp"

namespace p6091_neo {
using u64 = unsigned long long;
using u128 = unsigned __int128;

inline u64 pow_mod(u64 a, u64 e, u64 m) {
  u64 r = 1 % m;
  for (a %= m; e; e >>= 1) {
    if (e & 1) r = u64(u128(r) * a % m);
    a = u64(u128(a) * a % m);
  }
  return r;
}

inline u64 gcd_u64(u64 a, u64 b) {
  while (b) {
    const u64 t = a % b;
    a = b, b = t;
  }
  return a;
}

// 集めた原始根の列から、d 個おきに取った形 [c, g_d, g_{2d}, ...] にする。
inline std::vector<u64> finish(const std::vector<u64>& all, u64 d) {
  std::vector<u64> r{all.size()};
  for (u64 i = d; i <= all.size(); i += d) r.push_back(all[i - 1]);
  return r;
}

// [c, g_d, g_{2d}, ...]。原始根が無ければ [0]。
inline std::vector<u64> solve(u64 n, u64 d) {
  if (n == 2) return finish({1}, d);
  if (n == 4) return finish({3}, d);
  const auto fn = factorize_pairs(n);
  u64 p = 0, pk = 1;
  int k = 0;
  bool odd_prime_power = false, twice_odd_prime_power = false;
  if (fn.size() == 1 && fn[0].first != 2) {
    p = fn[0].first, pk = n, k = fn[0].second, odd_prime_power = true;
  } else if (fn.size() == 2 && fn[0].first == 2 && fn[0].second == 1) {
    p = fn[1].first, pk = n / 2, k = fn[1].second, twice_odd_prime_power = true;
  }
  if (!odd_prime_power && !twice_odd_prime_power) return {0};
  u64 g = primitive_root(p);
  // g が mod p^2 で p - 1 乗が 1 なら、g + p が p^2 の原始根になる (k >= 2 のときだけ要る)。
  if (k >= 2 && pow_mod(g, p - 1, p * p) == 1) g += p;
  // 2p^k の原始根は mod p^k の原始根のうち奇数のもの。
  if (twice_odd_prime_power && (g & 1) == 0) g += pk;
  const u64 phi = pk / p * (p - 1);
  std::vector<u64> all;
  all.reserve(phi);
  for (u64 a = 1; a <= phi; ++a)
    if (gcd_u64(a, phi) == 1) all.push_back(pow_mod(g, a, n));
  std::sort(all.begin(), all.end());
  return finish(all, d);
}
}

inline std::vector<std::vector<unsigned long long>> run(
    const std::vector<std::array<unsigned long long, 2>>& qs) {
  std::vector<std::vector<unsigned long long>> r;
  r.reserve(qs.size());
  for (const auto& e : qs) r.push_back(p6091_neo::solve(e[0], e[1]));
  return r;
}
