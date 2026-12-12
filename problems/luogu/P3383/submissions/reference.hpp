#pragma once
#include <cmath>
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。ライブラリは読まない。
// 奇数のビットだけを持つエラトステネスの篩で n 以下の素数を小さい順に集め、k 番目を引く。
// i が 2i + 1 を表すように、n / 2 + 1 個のビットで篩う。
namespace luogu_p3383_ref {
using u64 = unsigned long long;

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
}  // namespace luogu_p3383_ref

inline std::vector<unsigned> run(unsigned n, const std::vector<unsigned> &ks) {
  const std::vector<unsigned> ps = luogu_p3383_ref::primes_upto(n);
  std::vector<unsigned> res;
  res.reserve(ks.size());
  for (auto k : ks) res.push_back(ps[k - 1]);
  return res;
}
