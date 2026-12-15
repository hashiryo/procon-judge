#pragma once
// 愚直解 (提出ではない)。c_n = 2^C(n,2) - Σ_{k=1}^{n-1} C(n-1,k-1) c_k 2^C(n-k,2) を O(N^2) で回す。
// 参照実装と seed 1000 以上の小さい入力 (N <= 2000) で突き合わせる。
#include <cassert>
#include <vector>

#include "neo/base/core/algebra/ZMod.hpp"

inline std::vector<unsigned> run(int n) {
  using Mint = ZMod<998244353>;
  std::vector<Mint> fact(n + 1, 1), ifact(n + 1, 1), g(n + 1, 1);
  for (int i = 1; i <= n; ++i) fact[i] = fact[i - 1] * Mint(i);
  if (n >= 0) ifact[n] = fact[n].inv();
  for (int i = n; i >= 1; --i) ifact[i - 1] = ifact[i] * Mint(i);
  Mint p2 = 1;
  for (int i = 1; i <= n; ++i) g[i] = g[i - 1] * p2, p2 *= Mint(2);
  auto binom = [&](int a, int b) -> Mint { return b < 0 || b > a ? Mint(0) : fact[a] * ifact[b] * ifact[a - b]; };
  std::vector<Mint> c(n + 1);
  for (int i = 1; i <= n; ++i) {
    Mint s = 0;
    for (int k = 1; k < i; ++k) s += binom(i - 1, k - 1) * c[k] * g[i - k];
    c[i] = g[i] - s;
  }
  std::vector<unsigned> r(n);
  for (int i = 1; i <= n; ++i) r[i - 1] = c[i].val();
  return r;
}
