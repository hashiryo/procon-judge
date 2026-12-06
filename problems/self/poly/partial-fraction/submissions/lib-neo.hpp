#pragma once
// NeoLibrary の部分分数分解 (neo/base/core/poly/partial_fraction.hpp)。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/partial_fraction.hpp"
inline vector<u32> run(const vector<u32>& f, const vector<u32>& a) {
  using Z = ZMod<998244353>;
  vector<Z> F(f.size()), A(a.size());
  for (size_t i = 0; i < f.size(); ++i) F[i] = Z::raw(f[i]);
  for (size_t i = 0; i < a.size(); ++i) A[i] = Z::raw(a[i]);
  const vector<Z> c = partial_fraction(F, A);
  vector<u32> res(c.size());
  for (size_t i = 0; i < c.size(); ++i) res[i] = c[i].val();
  return res;
}
