#pragma once
#include <vector>

#include "neo/algo/count/nt/partition_function.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"

// NeoLibrary の partition_function を呼ぶ。yosupo-partition-function の lib-neo.hpp と同じ部品で、
// 五角数定理の列の逆元を NTT で取る O(n log n)。f(0) は捨てて f(1)..f(n) を返す。
inline std::vector<unsigned long long> run(int n) {
  using K = ZMod<998244353>;
  const std::vector<K> p = partition_function<K>(n);
  std::vector<unsigned long long> r(n);
  for (int i = 1; i <= n; ++i) r[i - 1] = p[i].val();
  return r;
}
