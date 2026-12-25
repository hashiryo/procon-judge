#pragma once
// 段 0: 合成の繰り返し二乗。f^{<k>} を 2 進展開で log k 回の合成で作り、合成は NeoLibrary の compose を使う。
// 正しさの基準にする素直な実装で、速さは合成の回数だけ k に依存する。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/compose.hpp"
inline std::vector<unsigned> run(int n, unsigned long long k, const std::vector<unsigned>& f) {
  using Z = ZMod<998244353>;
  std::vector<Z> base(n), res(n);
  for (int i = 0; i < n; ++i) base[i] = Z::raw(f[i]);
  if (n >= 2) res[1] = Z(1);
  while (k) {
    if (k & 1) res = compose(base, res, n);
    k >>= 1;
    if (k) base = compose(base, base, n);
  }
  std::vector<unsigned> ans(n);
  for (int i = 0; i < n; ++i) ans[i] = res[i].val();
  return ans;
}
