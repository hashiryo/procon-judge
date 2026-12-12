#pragma once
#include <cmath>
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。ライブラリは読まない。
// 奇数のビットのエラトステネスの篩で n 未満の素数を小さい順に集め、0 番目から
// 100 個おき (1 個目、101 個目、…) のものを返す。
namespace spoj_tdprimes_ref {
using u64 = unsigned long long;

inline std::vector<unsigned> primes_below(unsigned n) {
  std::vector<unsigned> ps;
  if (n > 2) ps.push_back(2);
  if (n <= 3) return ps;
  const unsigned lim = n - 1;
  const std::size_t half = (std::size_t)(lim >> 1) + 1;
  std::vector<bool> composite(half, false);
  for (std::size_t i = 1; 2 * i + 1 <= lim; ++i) {
    if (composite[i]) continue;
    const u64 p = 2 * i + 1;
    if (p * p > lim) break;
    for (u64 j = p * p; j <= lim; j += 2 * p) composite[(std::size_t)(j >> 1)] = true;
  }
  const std::size_t bound = lim < 32 ? 16 : (std::size_t)(1.26 * (double)lim / std::log((double)lim)) + 16;
  ps.reserve(bound);
  for (std::size_t i = 1; i < half; ++i) {
    const unsigned x = (unsigned)(2 * i + 1);
    if (x > lim) break;
    if (!composite[i]) ps.push_back(x);
  }
  return ps;
}
}  // namespace spoj_tdprimes_ref

inline std::vector<unsigned> run(unsigned n) {
  const std::vector<unsigned> ps = spoj_tdprimes_ref::primes_below(n);
  std::vector<unsigned> res;
  res.reserve(ps.size() / 100 + 1);
  for (std::size_t i = 0; i < ps.size(); i += 100) res.push_back(ps[i]);
  return res;
}
