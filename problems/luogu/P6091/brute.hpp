#pragma once
#include <array>
#include <vector>

// pj testdata crosscheck の愚直解。1 から n - 1 までの数 g を全部試し、n と互いに素で位数が
// φ(n) のものを原始根として集める。位数は g^φ(n) = 1 と、φ(n) の素因数 q ごとの
// g^(φ(n)/q) ≠ 1 で確かめる。seed 1000 以上が出す、n <= 2000 の小さい入力だけに使う。
namespace p6091_brute {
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

inline std::vector<u64> solve(u64 n, u64 d) {
  u64 phi = n, m = n;
  for (u64 q = 2; q * q <= m; ++q) {
    if (m % q) continue;
    while (m % q == 0) m /= q;
    phi -= phi / q;
  }
  if (m > 1) phi -= phi / m;
  std::vector<u64> primes;
  u64 t = phi;
  for (u64 q = 2; q * q <= t; ++q) {
    if (t % q) continue;
    while (t % q == 0) t /= q;
    primes.push_back(q);
  }
  if (t > 1) primes.push_back(t);
  std::vector<u64> roots;
  for (u64 g = 1; g < n; ++g) {
    if (gcd_u64(g, n) != 1) continue;
    if (pow_mod(g, phi, n) != 1) continue;
    bool good = true;
    for (auto q : primes)
      if (pow_mod(g, phi / q, n) == 1) good = false;
    if (good) roots.push_back(g);
  }
  std::vector<u64> r{roots.size()};
  for (u64 i = d; i <= roots.size(); i += d) r.push_back(roots[i - 1]);
  return r;
}
}

inline std::vector<std::vector<unsigned long long>> run(
    const std::vector<std::array<unsigned long long, 2>>& qs) {
  std::vector<std::vector<unsigned long long>> r;
  r.reserve(qs.size());
  for (const auto& e : qs) r.push_back(p6091_brute::solve(e[0], e[1]));
  return r;
}
