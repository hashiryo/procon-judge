#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。ライブラリは読まない。
//
// S = 2 + 3 + ... + P から P を求める。S を漸近 li(P^2) で逆に解いて P の当たりを付け、
// P の近くで Lucy_Hedgehog の DP により素数の和を厳密に計算し、残りを区間篩で詰める。
//   1. x0 = li(x^2) <= S を満たす最大の x (二分探索、8 項の漸近展開)
//   2. sx = Σ_{p <= x0} p を Lucy の DP で厳密に出す。S との差 D = S - sx
//   3. D を素数の密度 x / ln x で距離に直し、その幅が小さければ区間篩で P を探す
//   4. 幅が大きければ x0 を動かして 2 からやり直す
// Lucy の DP は素数の和の表 1 本だけを作る (π の表は作らない)。
namespace sumprim2_ref {
using u64 = unsigned long long;
using i64 = long long;
using i128 = __int128;
using u128 = unsigned __int128;

// Σ_{p <= n} p を Lucy_Hedgehog の DP で返す。v の列 {n/1, ..., n/r, ..., 1}
// (r = floor(sqrt(n))) を降順に持ち、S[v] を「v 以下の、まだ処理していない素数の
// どれでも割り切れない数の和」にする。p <= r の間、p が素数なら
// S[v] -= p * (S[v/p] - S[p-1]) を v >= p^2 の各 v で行う。終わると S[n] が Σ_{p<=n} p。
[[gnu::noinline]] inline u128 prime_sum_lucy(u64 n) {
  if (n < 2) return 0;
  u64 r = (u64)std::sqrt((double)n);
  while ((r + 1) * (r + 1) <= n) ++r;
  while (r * r > n) --r;
  std::vector<u64> v;
  v.reserve(2 * r);
  for (u64 i = 1; i <= r; ++i) v.push_back(n / i);
  for (u64 x = v.back() - 1; x >= 1; --x) v.push_back(x);
  const std::size_t sz = v.size();
  std::vector<u128> s(sz);
  for (std::size_t i = 0; i < sz; ++i) s[i] = (u128)v[i] * (v[i] + 1) / 2 - 1;
  // v の値から添字へ。v = n/i (i <= r) は i - 1、v <= r は大きい側の末尾から数える。
  const auto idx = [&](u64 x) -> std::size_t { return x <= r ? sz - x : n / x - 1; };
  for (u64 p = 2; p <= r; ++p)
    if (s[idx(p)] != s[idx(p - 1)]) {  // p は素数
      const u128 sp = s[idx(p - 1)];
      const u64 p2 = p * p;
      for (std::size_t i = 0; i < sz && v[i] >= p2; ++i) s[i] -= (u128)p * (s[idx(v[i] / p)] - sp);
    }
  return s[0];
}

// S 以下の素数の和が S になる最初の当たり。A(x) = li(x^2) の漸近展開 (8 項) で
// A(x) <= S を満たす最大の x を二分探索で返す。x = 10^12 でも相対誤差は 1e-6 程度で、
// P との差は 10^5 ほどに収まる。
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
    const int LIM = 1000000;
    std::vector<bool> comp(LIM + 1);
    for (int i = 2; i <= LIM; ++i)
      if (!comp[i]) {
        primes.push_back((u64)i);
        for (long long j = (long long)i * i; j <= LIM; j += i) comp[(std::size_t)j] = true;
      }
    cum.resize(primes.size() + 1);
    for (std::size_t i = 0; i < primes.size(); ++i) cum[i + 1] = cum[i] + primes[i];
  }
};
inline const SmallTable &small_table() {
  static const SmallTable t;
  return t;
}

// 1e6 以下の素数 (区間篩の基底)。
inline const std::vector<u64> &base_primes() {
  return small_table().primes;
}

// [lo, hi] の素数を昇順に out に足す。hi <= 10^12 なので、基底は 1e6 までで足りる。
inline void sieve_interval(u64 lo, u64 hi, std::vector<u64> &out) {
  out.clear();
  if (lo < 2) lo = 2;
  if (lo > hi) return;
  std::vector<char> mark(std::size_t(hi - lo + 1), 0);
  for (u64 p : base_primes()) {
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

// 答えを求める。S は素数 2, 3, ..., P の和 (0 < P <= 10^12)。
inline u64 solve(u128 S) {
  // 小さい S は 1e6 までの篩の累積和から引く。
  {
    const SmallTable &t = small_table();
    if (S <= (u128)t.cum.back()) {
      const auto it = std::lower_bound(t.cum.begin(), t.cum.end(), (u64)S);
      if (it != t.cum.end() && *it == (u64)S) return t.primes[std::size_t(it - t.cum.begin()) - 1];
      return 0;  // この S になる素数は無い (本番の入力では起きない)
    }
  }
  u64 x = estimate_position(S);
  constexpr u64 WINDOW = 4000000;
  for (int iter = 0; iter < 8; ++iter) {
    const u128 sx = prime_sum_lucy(x);
    const i128 D = (i128)S - (i128)sx;
    if (D == 0) return largest_prime_leq(x);
    // 動かす距離の目安。素数の和の密度は x / ln x。
    const long double dist = (long double)D * logl((long double)x) / (long double)x;
    const long double adist = dist < 0 ? -dist : dist;
    if (adist <= (long double)WINDOW) {
      const u64 span = (u64)adist + 4000;
      std::vector<u64> ps;
      u64 lo, hi;
      if (D > 0) lo = x + 1, hi = x + span;
      else lo = x > span ? x - span : 2, hi = x;
      sieve_interval(lo, hi, ps);
      // 区間の外の和を出して、昇順に足していく。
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
      // 届かなかった。x を区間の端へ動かして D の計算からやり直す。
      x = D > 0 ? hi : (lo > 2 ? lo - 1 : 2);
      continue;
    }
    // Newton の 1 歩。動かす量は x の 20% までにする。
    long double step = dist;
    if (step > (long double)x / 5) step = (long double)x / 5;
    if (step < -((long double)x * 4 / 5)) step = -((long double)x * 4 / 5);
    if (step > 0) x = std::min<u64>(1000000000000ull, x + (u64)step);
    else x = (u64)((long double)x + step) < 2 ? 2 : (u64)((long double)x + step);
  }
  return 0;
}
}  // namespace sumprim2_ref

inline unsigned long long run(unsigned __int128 s) { return sumprim2_ref::solve(s); }
