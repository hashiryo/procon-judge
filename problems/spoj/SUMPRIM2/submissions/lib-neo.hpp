#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "neo/algo/count/nt/sum_on_primes.hpp"
#include "neo/base/core/nt/enumerate_primes.hpp"

// NeoLibrary の sum_on_primes (sums_of_powers_on_primes、Lucy_Hedgehog の DP) で
// Σ_{p <= x} p を出し、漸近で当たりを付けて区間篩で詰める。区間篩の基底素数は
// enumerate_primes (30 の車輪の篩) から取る。
namespace sumprim2_neo {
using u64 = unsigned long long;
using i64 = long long;
using i128 = __int128;
using u128 = unsigned __int128;

[[gnu::noinline]] inline u128 prime_sum(u64 n) {
  if (n < 1) return 0;
  // D = 1 で、0 乗和 (π) の表も一緒に作られる。[1] だけを使う。
  return sums_of_powers_on_primes<u128>(n, 1)[1].sum();
}

// A(x) = li(x^2) の漸近展開 (8 項) で A(x) <= S を満たす最大の x を二分探索で返す。
inline u64 estimate_position(u128 S) {
  const long double target = (long double)S;
  u64 lo = 2, hi = 1000000000000ull;
  const auto A = [](long double x) {
    const long double L = 2 * logl(x);
    long double term = 1, sum = 1;
    for (int k = 1; k < 9; ++k) term *= (long double)k / L, sum += term;
    return x * x / L * sum;
  };
  while (lo < hi) {
    const u64 mid = lo + (hi - lo + 1) / 2;
    if (A((long double)mid) <= target) lo = mid;
    else hi = mid - 1;
  }
  return lo;
}

// 1e6 以下の素数と、その累積和。小さい S を直接引くために使う。
struct SmallTable {
  std::vector<u64> primes, cum;
  SmallTable() {
    const std::vector<unsigned> ps = enumerate_primes(1000000u);
    for (unsigned p : ps) primes.push_back((u64)p);
    cum.resize(primes.size() + 1);
    for (std::size_t i = 0; i < primes.size(); ++i) cum[i + 1] = cum[i] + primes[i];
  }
};
inline const SmallTable &small_table() {
  static const SmallTable t;
  return t;
}

// [lo, hi] の素数を昇順に out に足す。hi <= 10^12 なので、基底は 1e6 までで足りる。
inline void sieve_interval(u64 lo, u64 hi, std::vector<u64> &out) {
  out.clear();
  if (lo < 2) lo = 2;
  if (lo > hi) return;
  std::vector<char> mark(std::size_t(hi - lo + 1), 0);
  for (u64 p : small_table().primes) {
    if (p * p > hi) break;
    u64 start = p * p;
    if (start < lo) start = (lo + p - 1) / p * p;
    for (u64 m = start; m <= hi; m += p) mark[std::size_t(m - lo)] = 1;
  }
  for (u64 x = lo; x <= hi; ++x)
    if (!mark[std::size_t(x - lo)]) out.push_back(x);
}

// x 以下の最大の素数。
inline u64 largest_prime_leq(u64 x) {
  if (x < 2) return 0;
  for (u64 hi = x;;) {
    const u64 lo = hi > 200000 ? hi - 200000 : 2;
    std::vector<u64> ps;
    sieve_interval(lo, hi, ps);
    if (!ps.empty()) return ps.back();
    if (lo == 2) return 0;
    hi = lo - 1;
  }
}

inline u64 solve(u128 S) {
  {
    const SmallTable &t = small_table();
    if (S <= (u128)t.cum.back()) {
      const auto it = std::lower_bound(t.cum.begin(), t.cum.end(), (u64)S);
      if (it != t.cum.end() && *it == (u64)S) return t.primes[std::size_t(it - t.cum.begin()) - 1];
      return 0;
    }
  }
  u64 x = estimate_position(S);
  constexpr u64 WINDOW = 4000000;
  for (int iter = 0; iter < 8; ++iter) {
    const u128 sx = prime_sum(x);
    const i128 D = (i128)S - (i128)sx;
    if (D == 0) return largest_prime_leq(x);
    const long double dist = (long double)D * logl((long double)x) / (long double)x;
    const long double adist = dist < 0 ? -dist : dist;
    if (adist <= (long double)WINDOW) {
      const u64 span = (u64)adist + 4000;
      std::vector<u64> ps;
      u64 lo, hi;
      if (D > 0) lo = x + 1, hi = x + span;
      else lo = x > span ? x - span : 2, hi = x;
      sieve_interval(lo, hi, ps);
      u128 cur;
      if (D > 0) {
        cur = sx;
      } else {
        u128 inside = 0;
        for (u64 p : ps) inside += p;
        cur = sx - inside;
      }
      for (u64 p : ps) {
        cur += p;
        if (cur == S) return p;
        if (D > 0 && cur > S) break;
      }
      x = D > 0 ? hi : (lo > 2 ? lo - 1 : 2);
      continue;
    }
    long double step = dist;
    if (step > (long double)x / 5) step = (long double)x / 5;
    if (step < -((long double)x * 4 / 5)) step = -((long double)x * 4 / 5);
    if (step > 0) x = std::min<u64>(1000000000000ull, x + (u64)step);
    else x = (u64)((long double)x + step) < 2 ? 2 : (u64)((long double)x + step);
  }
  return 0;
}
}  // namespace sumprim2_neo

inline unsigned long long run(unsigned __int128 s) { return sumprim2_neo::solve(s); }
