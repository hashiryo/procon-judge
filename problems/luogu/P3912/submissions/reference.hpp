#pragma once
#include <cstddef>
#include <vector>
// 期待出力を作る参照実装。Lucy_Hedgehog の DP を自己完結で写したもので、ライブラリは読まない。
// V = {n/1, n/2, ..., n/r, ..., 2, 1} (r = floor(sqrt(n))) を降順に持ち、S[v] を
// 「v 以下の、まだ処理していない素数のどれでも割り切れない数の個数」にする。p <= r の間、
// p が素数なら S[v] -= S[v/p] - S[p-1] を v >= p^2 の各 v で行う。終わると S[n] が π(n)。
// O(n^{3/4}) で、n = 10^8 なら 0.1 秒ほど。本番の 10 ケース (n <= 10^8) と、seed 1000 以上の
// 300 ケース (n <= 10^6) を篩 (brute.hpp) と比べて一致した。
namespace p3912_ref {
using u64 = unsigned long long;

inline u64 isqrt(u64 n) {
  u64 r = 0;
  for (u64 lo = 0, hi = n < 3037000500ull ? n / 2 + 1 : 3037000500ull; lo <= hi;) {
    const u64 mid = lo + (hi - lo) / 2;
    if (mid * mid <= n) r = mid, lo = mid + 1;
    else hi = mid - 1;
  }
  return r;
}

inline u64 prime_pi_lucy(u64 n) {
  if (n < 2) return 0;
  const u64 r = isqrt(n);
  std::vector<u64> v;
  v.reserve(2 * r);
  for (u64 i = 1; i <= r; ++i) v.push_back(n / i);
  for (u64 x = v.back() - 1; x >= 1; --x) v.push_back(x);
  const std::size_t size = v.size();
  std::vector<u64> s(size);
  for (std::size_t i = 0; i < size; ++i) s[i] = v[i] - 1;
  // v の値から添字へ。v = n/i (i <= r) は i - 1、v <= r は大きい側の末尾から数える。
  const auto idx = [&](u64 x) -> std::size_t { return x <= r ? size - x : n / x - 1; };
  for (u64 p = 2; p <= r; ++p)
    if (s[idx(p)] != s[idx(p - 1)]) {  // p は素数
      const u64 sp = s[idx(p - 1)];
      const u64 p2 = p * p;
      for (std::size_t i = 0; i < size && v[i] >= p2; ++i) s[i] -= s[idx(v[i] / p)] - sp;
    }
  return s[0];
}
}
// n 以下の素数の個数。この問題の範囲 (1 <= n <= 10^8) で使う。
inline unsigned long long run(unsigned long long n) { return p3912_ref::prime_pi_lucy(n); }
