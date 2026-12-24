#pragma once
// 参照解。定数項を f に移してから、f を B 項ずつに区切る方法 (Brent-Kung)。h = g - g(0) の冪を B 個作り、
// 区切りごとの 1 次結合を h^B の Horner 法で足す。掛け算は multivariate_convolve。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/convolve/multivariate.hpp"
#include "neo/base/core/poly/taylor_shift.hpp"
inline std::vector<unsigned> solve(const std::vector<int>& dim, const std::vector<unsigned>& f, const std::vector<unsigned>& g) {
  using Z = ZMod<998244353>;
  const size_t n = g.size();
  size_t top = 0;  // h の top + 1 乗は 0
  for (int d : dim) top += d - 1;
  std::vector<Z> h(g.begin(), g.end()), fz(f.begin(), f.end());
  const Z c = h[0];
  h[0] = Z();
  fz = taylor_shift(fz, c);
  fz.resize(top + 1);
  const int m = int(fz.size());
  int B = 1;
  while (B * B < m) ++B;
  std::vector<std::vector<Z>> pw(B + 1, std::vector<Z>(n));
  pw[0][0] = Z(1);
  for (int i = 1; i <= B; ++i) pw[i] = multivariate_convolve<Ntt>(dim, pw[i - 1], h);
  std::vector<Z> r(n);
  for (int j = (m + B - 1) / B; j--;) {
    r = multivariate_convolve<Ntt>(dim, r, pw[B]);
    for (int i = 0; i < B && j * B + i < m; ++i) {
      const Z a = fz[j * B + i];
      for (size_t t = 0; t < n; ++t) r[t] += a * pw[i][t];
    }
  }
  std::vector<unsigned> res(n);
  for (size_t t = 0; t < n; ++t) res[t] = r[t].val();
  return res;
}
