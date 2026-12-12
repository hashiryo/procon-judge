#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。n 以下の無平方数の個数は Q(n) = Σ_{d=1}^{⌊√n⌋} μ(d) ⌊n/d^2⌋。
// μ の篩と累積和 M を √(最大の n) まで作り、d <= n^{1/3} は 1 つずつ足し、
// その先は ⌊n/d^2⌋ が同じになる d の区間を M の差でまとめる。
namespace spoj_sqfree_internal {
using u64 = unsigned long long;
using i64 = long long;

inline u64 isqrt(u64 n) {
  u64 r = (u64)std::sqrt((double)n);
  while (r > 0 && r > n / r) --r;
  while ((r + 1) <= n / (r + 1)) ++r;
  return r;
}

inline u64 icbrt(u64 n) {
  u64 r = (u64)std::cbrt((double)n);
  while (r > 0 && r * r * r > n) --r;
  while ((r + 1) * (r + 1) * (r + 1) <= n) ++r;
  return r;
}

// μ の線形篩と、その累積和 M[y] = Σ_{e<=y} μ(e)。
struct Mertens {
  u64 D = 0;
  std::vector<signed char> mu;
  std::vector<int> M;
  void build(u64 D_) {
    D = D_;
    mu.assign(D + 1, 0);
    M.assign(D + 1, 0);
    std::vector<unsigned> primes;
    std::vector<char> comp(D + 1, 0);
    if (D >= 1) mu[1] = 1;
    for (u64 i = 2; i <= D; ++i) {
      if (!comp[i]) primes.push_back((unsigned)i), mu[i] = -1;
      for (unsigned p : primes) {
        const u64 v = i * (u64)p;
        if (v > D) break;
        comp[v] = 1;
        if (i % p == 0) break;
        mu[v] = (signed char)-mu[i];
      }
    }
    int s = 0;
    for (u64 i = 1; i <= D; ++i) s += mu[i], M[i] = s;
  }
};

inline i64 count(u64 n, const Mertens &mt) {
  if (!n) return 0;
  const u64 R = isqrt(n), D = std::min(mt.D, R);
  const u64 D0 = std::min(D, icbrt(n));
  i64 total = 0;
  for (u64 d = 1; d <= D0; ++d) total += (i64)mt.mu[d] * (i64)(n / (d * d));
  for (u64 d = D0 + 1; d <= D;) {
    const u64 v = n / (d * d), d2 = std::min(D, isqrt(n / v));
    total += (i64)v * (i64)(mt.M[d2] - mt.M[d - 1]);
    d = d2 + 1;
  }
  return total;
}
}  // namespace spoj_sqfree_internal

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  using namespace spoj_sqfree_internal;
  u64 N = 0;
  for (auto n : ns) N = std::max(N, n);
  Mertens mt;
  mt.build(isqrt(N));
  std::vector<u64> res;
  res.reserve(ns.size());
  for (auto n : ns) res.push_back((u64)count(n, mt));
  return res;
}
