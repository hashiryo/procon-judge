#pragma once
#include <algorithm>
#include <array>
#include <vector>
// NeoLibrary の primitive_root と factorize_pairs を呼ぶ。primitive_root は合成数の法にも広がり、
// 1、2、4、p^k、2p^k の原始根を返し、原始根を持たない n では 0 を返す。p^k と 2p^k への持ち上げは
// ライブラリの中にある。そのあと g^a (gcd(a, φ(n)) = 1) を集めて並べる。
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
  const u64 g = primitive_root(n);
  if (g == 0) return {0};
  u64 phi = n;
  for (const auto& [p, e] : factorize_pairs(n)) phi -= phi / p;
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
