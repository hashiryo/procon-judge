#pragma once
#include <cmath>
#include <cstddef>
#include <vector>

// 比べ相手の提出。ライブラリは読まない。Lucy_Hedgehog の DP を素数の和の表 1 本だけで
// 写したもので、l-1 が ⌊r/i⌋ の形なら同じ表から引く。lib-neo との違いは、NeoLibrary の
// sum_on_primes が 0 乗和 (π) の表も一緒に作ることだけ。
namespace loj6202_naive {
using u64 = unsigned long long;
using u128 = unsigned __int128;

inline u64 isqrt(u64 n) {
  u64 r = (u64)std::sqrt((double)n);
  while ((u128)(r + 1) * (r + 1) <= n) ++r;
  while ((u128)r * r > n) --r;
  return r;
}

// v が ⌊N/i⌋ の形か。
inline bool in_quotients(u64 N, u64 v) { return v <= isqrt(N) || N / (N / v) == v; }

// Σ_{p <= x} p を、⌊n/i⌋ の位置にだけ持つ表。
struct Lucy {
  u64 n, r;
  std::vector<u64> v;
  std::vector<u128> s;
  explicit Lucy(u64 n_) : n(n_), r(isqrt(n_)) {
    v.reserve(2 * r);
    for (u64 i = 1; i <= r; ++i) v.push_back(n / i);
    for (u64 x = v.back() - 1; x >= 1; --x) v.push_back(x);
    const std::size_t sz = v.size();
    s.resize(sz);
    for (std::size_t i = 0; i < sz; ++i) s[i] = (u128)v[i] * (v[i] + 1) / 2 - 1;
    for (u64 p = 2; p <= r; ++p)
      if (at(p) != at(p - 1)) {  // p は素数
        const u128 sp = at(p - 1);
        const u64 p2 = p * p;
        for (std::size_t i = 0; i < sz && v[i] >= p2; ++i) s[i] -= (u128)p * (at(v[i] / p) - sp);
      }
  }
  // x in {⌊n/i⌋}
  u128 at(u64 x) const { return s[x <= r ? s.size() - x : n / x - 1]; }
  u128 operator()(u64 x) const { return x ? at(x) : 0; }
};

inline u128 prime_sum(u64 n) { return n < 2 ? 0 : Lucy(n)(n); }
}  // namespace loj6202_naive

inline unsigned __int128 run(unsigned long long l, unsigned long long r) {
  using namespace loj6202_naive;
  if (l <= 1) return prime_sum(r);
  const u64 lm = l - 1;
  if (in_quotients(r, lm)) {
    const Lucy t(r);
    return t(r) - t(lm);
  }
  return prime_sum(r) - prime_sum(lm);
}
