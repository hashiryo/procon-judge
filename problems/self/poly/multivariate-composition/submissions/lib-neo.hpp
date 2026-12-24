#pragma once
// NeoLibrary の multivariate_compose (zhoukangyang の方法。変数を 1 つずつ Taylor 展開で消す)。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/multivariate_compose.hpp"
inline std::vector<unsigned> solve(const std::vector<int>& dim, const std::vector<unsigned>& f, const std::vector<unsigned>& g) {
  using Z = ZMod<998244353>;
  const std::vector<Z> fz(f.begin(), f.end()), gz(g.begin(), g.end());
  const std::vector<Z> r = multivariate_compose(dim, fz, gz);
  std::vector<unsigned> res(r.size());
  for (size_t i = 0; i < r.size(); ++i) res[i] = r[i].val();
  return res;
}
