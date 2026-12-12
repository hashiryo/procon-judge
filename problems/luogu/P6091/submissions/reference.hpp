#pragma once
#include <algorithm>
#include <array>
#include <utility>
#include <vector>
// 比べ相手の参照実装。ライブラリは読まない。n を試し割りで分解して、原始根を持つ形
// (2、4、p^k、2p^k) かを決める。原始根は 2 から順に候補を試し、位数が φ(n) になるかを
// 直接確かめて 1 つ見つけ、その累乗 g^a (gcd(a, φ(n)) = 1) を全部集めて並べる。
namespace p6091_ref {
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

inline u64 gcd_u64(u64 a, u64 b) {
  while (b) {
    const u64 t = a % b;
    a = b, b = t;
  }
  return a;
}

// n <= 10^6 の素因数分解 (素数の昇順、指数付き)。
inline std::vector<std::pair<u64, int>> factor(u64 n) {
  std::vector<std::pair<u64, int>> f;
  for (u64 d = 2; d * d <= n; ++d) {
    if (n % d) continue;
    int e = 0;
    do n /= d, ++e;
    while (n % d == 0);
    f.emplace_back(d, e);
  }
  if (n > 1) f.emplace_back(n, 1);
  return f;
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
  const auto fn = factor(n);
  u64 p = 0, pk = 1;
  bool ok = false;
  if (fn.size() == 1 && fn[0].first != 2) {
    p = fn[0].first, pk = n, ok = true;
  } else if (fn.size() == 2 && fn[0].first == 2 && fn[0].second == 1) {
    p = fn[1].first, pk = n / 2, ok = true;
  }
  if (!ok) return {0};
  const u64 phi = pk / p * (p - 1);  // φ(n)
  const auto fp = factor(phi);
  const auto is_primitive = [&](u64 g) {
    if (gcd_u64(g, n) != 1) return false;
    if (pow_mod(g, phi, n) != 1) return false;
    for (const auto& [q, e] : fp)
      if (pow_mod(g, phi / q, n) == 1) return false;
    return true;
  };
  u64 g = 2;
  while (!is_primitive(g)) ++g;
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
  for (const auto& e : qs) r.push_back(p6091_ref::solve(e[0], e[1]));
  return r;
}
