#pragma once
// 段 0: 合成の繰り返し二乗。row は f^{<m>} を 2 進展開で求める。col は f^{<m>} から f を合成し続けて
// f^{<m+i>} の [x^{n-1}] を n 個読む。合成は NeoLibrary の compose を使う素直な実装で、
// 大きい n では n 回の合成に時間がかかる。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/compose.hpp"
inline std::vector<unsigned> run(int n, unsigned long long k, const std::vector<unsigned>& f) {
  using Z = ZMod<998244353>;
  std::vector<Z> fz(n), base(n), row(n);
  for (int i = 0; i < n; ++i) fz[i] = Z::raw(f[i]);
  base = fz;
  if (n >= 2) row[1] = Z(1);
  for (unsigned long long e = k; e; e >>= 1) {
    if (e & 1) row = compose(base, row, n);
    if (e >> 1) base = compose(base, base, n);
  }
  std::vector<unsigned> res(2 * n, 0);
  for (int i = 0; i < n; ++i) res[i] = row[i].val();
  std::vector<Z> cur = row;
  for (int i = 0; i < n; ++i) {
    res[n + i] = cur[n - 1].val();
    if (i + 1 < n) cur = compose(cur, fz, n);
  }
  return res;
}
