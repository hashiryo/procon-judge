#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。ライブラリは読まない。
// 奇数だけの区間篩。篩う素数は min(√hi, 10^7) までで、√hi がそれより大きいときは、残った数を Miller–Rabin の方法
// (2^64 未満で正しい 12 個の底) で確かめる。
namespace range_primes_ref {
using u64 = unsigned long long;
using u128 = unsigned __int128;

inline u64 pow_mod(u64 a, u64 e, u64 n) {
  u64 r = 1;
  for (a %= n; e; e >>= 1, a = (u64)((u128)a * a % n))
    if (e & 1) r = (u64)((u128)r * a % n);
  return r;
}
inline bool is_prime(u64 n) {
  if (n < 2) return false;
  for (u64 p : {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37})
    if (n % p == 0) return n == p;
  u64 d = n - 1;
  int s = 0;
  while (d % 2 == 0) d /= 2, ++s;
  for (u64 a : {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37}) {
    u64 x = pow_mod(a, d, n);
    bool ok = x == 1 || x == n - 1;
    for (int i = 1; i < s && !ok; ++i) x = (u64)((u128)x * x % n), ok = x == n - 1;
    if (!ok) return false;
  }
  return true;
}
inline const std::vector<unsigned> &base_primes() {
  static const std::vector<unsigned> ps = [] {
    constexpr unsigned L = 10000000;
    std::vector<bool> comp(L + 1, false);
    std::vector<unsigned> r;
    for (unsigned i = 3; i <= L; i += 2) {
      if (comp[i]) continue;
      r.push_back(i);
      for (u64 j = (u64)i * i; j <= L; j += 2 * i) comp[j] = true;
    }
    return r;
  }();
  return ps;
}
}  // namespace range_primes_ref

inline std::vector<unsigned long long> run(unsigned long long lo, unsigned long long hi) {
  using namespace range_primes_ref;
  std::vector<u64> res;
  if (lo <= 2 && 2 <= hi) res.push_back(2);
  if (lo < 3) lo = 3;
  lo |= 1;
  if (hi % 2 == 0 && hi > 0) --hi;
  if (lo > hi) return res;
  constexpr u64 B = 1 << 18;  // 1 区画の奇数の個数
  std::vector<unsigned char> comp;
  for (u64 l = lo;; l += 2 * B) {
    const u64 n = std::min<u64>(B, (hi - l) / 2 + 1), last = l + 2 * (n - 1);
    comp.assign(n, 0);
    bool sure = false;  // √last までの素数で篩い終えたか
    for (u64 p : base_primes()) {
      if (p * p > last) {
        sure = true;
        break;
      }
      u64 m = std::max(p, (l - 1) / p + 1);  // 最初に消す倍数 p m (m は奇数)
      m |= 1;
      for (u64 j = (u64)(((u128)p * m - l) / 2); j < n; j += p) comp[j] = 1;
    }
    for (u64 j = 0; j < n; ++j)
      if (!comp[j] && (sure || is_prime(l + 2 * j))) res.push_back(l + 2 * j);
    if (last == hi) break;
  }
  return res;
}
