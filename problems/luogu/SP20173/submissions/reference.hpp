#pragma once
#include <cmath>
#include <cstddef>
#include <vector>

// SPOJ DIVCNT2 (Counting Divisors (square)) の自己完結の参照実装。
// S_2(N) = Σ_{i=1}^{N} d(i²) を min_25 篩で求める。d(p^e) = 2e + 1 は乗法的で f(p) = 3。
// 素数の上の和 Σ_{p≤v} f(p) = 3π(v) を Lucy_Hedgehog の DP で商の列の上に作り、
// 最小の素因数の順に再帰して Σ_{n≤N} f(n) を出す。Θ(N^{3/4}/log N) 時間、Θ(√N) の場所。
// 1 ≤ N ≤ 10^12 を受け、1 ≤ N < 2^50 で使う。
namespace sp20173_internal {
using u64 = unsigned long long;
using u128 = unsigned __int128;

inline u64 isqrt(u64 n) {
  u64 r = (u64)std::sqrt((double)n);
  while ((u128)r * r > n) --r;
  while ((u128)(r + 1) * (r + 1) <= n) ++r;
  return r;
}

// d(p^e) の値。f(p^e) = 2e + 1。
[[gnu::always_inline]] inline u64 f_pe(unsigned e) { return 2 * (u64)e + 1; }

// g[v] = Σ_{p≤v} f(p) = 3π(v)。v ∈ {1..K} は g[v]、v = N/i (i ≤ K) は g[K+i] に置く。
struct Table {
  u64 n, K;
  std::vector<u64> g;
  std::vector<unsigned> ps;

  explicit Table(u64 n_) : n(n_), K(isqrt(n_)), g(2 * K + 1) {
    for (u64 i = 1; i <= K; ++i) g[i] = i - 1;          // 2..i の個数
    for (u64 i = 1; i <= K; ++i) g[K + i] = n / i - 1;  // 2..N/i の個数
    std::vector<char> comp(K + 1, 0);
    for (u64 p = 2; p <= K; ++p) {
      if (comp[p]) continue;
      ps.push_back((unsigned)p);
      for (u64 m = p * p; m <= K; m += p) comp[m] = 1;
      const u64 q = p * p, t = K / p, u = (n / q < K ? n / q : K);
      const u64 tk = g[p - 1], M = n / p;
      for (u64 i = 1; i <= t; ++i) g[K + i] -= g[K + i * p] - tk;
      // M/i と i/p は 2^20 未満なので、double の切り捨ては整数の割り算と一致する。
      for (u64 i = t + 1; i <= u; ++i) g[K + i] -= g[(u64)((double)M / i)] - tk;
      for (u64 i = K; i >= q; --i) g[i] -= g[(u64)((double)i / p)] - tk;
    }
    for (auto &v : g) v *= 3;
  }
  [[gnu::always_inline]] u64 G(u64 v) const { return v <= K ? g[v] : g[K + n / v]; }

  // すべての素因数が ps[j] 以上で、2 ≤ m ≤ n の Σ f(m)。m ≥ ps[j-1] で呼ぶ。
  u64 S(u64 m, std::size_t j) const {
    u64 ret = G(m) - (j ? g[ps[j - 1]] : 0);
    for (std::size_t i = j; i < ps.size(); ++i) {
      const u64 p = ps[i];
      if (p * p > m) break;
      u64 pe = p;
      for (unsigned e = 1; pe <= m / p; ++e, pe *= p) ret += f_pe(e) * S(m / pe, i + 1) + f_pe(e + 1);
    }
    return ret;
  }
  u64 sum() const { return S(n, 0) + 1; }
};
}  // namespace sp20173_internal

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  std::vector<unsigned long long> r(ns.size());
  for (std::size_t i = 0; i < ns.size(); ++i) r[i] = sp20173_internal::Table(ns[i]).sum();
  return r;
}
