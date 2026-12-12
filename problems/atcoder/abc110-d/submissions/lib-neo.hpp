#pragma once
#include "neo/algo/compute/nt/factorize.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/factorial.hpp"

// NeoLibrary の factorize_pairs で M を素因数分解し、指数 e について
// nHr(N, e) = C(N + e - 1, e) (指数 e を N 個の位置に配る場合の数) を掛ける。
// N + e - 1 < 10^5 + 30 なので、Factorial の表は N から少し延ばすだけで足りる。
inline long long run(int n, long long m) {
  using Mint = ZMod<1000000007>;
  Factorial<Mint> fac(n);
  Mint ans = 1;
  for (auto [p, e] : factorize_pairs((unsigned long long)m)) ans *= fac.nHr(n, e);
  return ans.val();
}
