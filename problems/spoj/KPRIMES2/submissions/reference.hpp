#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。ライブラリは読まない。
// k 番目の素数 p_k は、k >= 6 で p_k < k (ln k + ln ln k) が成り立つ (Rosser の評価)。
// その上限まで奇数のビットの篩を回して素数を集め、k 番目を引く。集めた数が足りなければ
// 上限を 2 倍して篩い直す。5×10^7 番目までなら上限は 10^9 の少し上になる。
namespace spoj_kprimes2_ref {
using u64 = unsigned long long;

// n 以下の素数を小さい順に返す。奇数のビットのエラトステネスの篩。
inline std::vector<unsigned> primes_upto(unsigned n) {
  std::vector<unsigned> ps;
  if (n >= 2) ps.push_back(2);
  if (n < 3) return ps;
  const std::size_t half = (std::size_t)(n >> 1) + 1;
  std::vector<bool> composite(half, false);
  for (std::size_t i = 1; 2 * i + 1 <= n; ++i) {
    if (composite[i]) continue;
    const u64 p = 2 * i + 1;
    if (p * p > n) break;
    for (u64 j = p * p; j <= n; j += 2 * p) composite[(std::size_t)(j >> 1)] = true;
  }
  const std::size_t bound =
      n < 32 ? 16 : (std::size_t)(1.26 * (double)n / std::log((double)n)) + 16;
  ps.reserve(bound);
  for (std::size_t i = 1; i < half; ++i) {
    const unsigned x = (unsigned)(2 * i + 1);
    if (x > n) break;
    if (!composite[i]) ps.push_back(x);
  }
  return ps;
}

// k 番目の素数。k >= 1。
inline unsigned kth_prime(unsigned k) {
  u64 bound = k < 6 ? 15
                    : (u64)((double)k * (std::log((double)k) + std::log(std::log((double)k)))) + 10;
  for (;;) {
    const std::vector<unsigned> ps = primes_upto((unsigned)bound);
    if (ps.size() >= k) return ps[k - 1];
    bound *= 2;
  }
}
}  // namespace spoj_kprimes2_ref

inline std::vector<unsigned> run(const std::vector<unsigned> &ks) {
  unsigned need = 0;
  for (auto k : ks) need = std::max(need, k);
  // 問いの最大に合わせて 1 回だけ篩い、すべての問いに答える。
  u64 bound = need < 6
                  ? 15
                  : (u64)((double)need * (std::log((double)need) + std::log(std::log((double)need))))
                        + 10;
  std::vector<unsigned> ps;
  for (;;) {
    ps = spoj_kprimes2_ref::primes_upto((unsigned)bound);
    if (ps.size() >= need) break;
    bound *= 2;
  }
  std::vector<unsigned> res;
  res.reserve(ks.size());
  for (auto k : ks) res.push_back(ps[k - 1]);
  return res;
}
