#pragma once
#include <vector>

#include "neo/base/core/nt/enumerate_primes.hpp"

// NeoLibrary の enumerate_primes で n 以下の素数をすべて作り (30 の車輪のビットの篩)、
// k 番目を引く。篩も q 回の表引きもこの関数の中で行う。
inline std::vector<unsigned> run(unsigned n, const std::vector<unsigned> &ks) {
  const std::vector<unsigned> ps = enumerate_primes(n);
  std::vector<unsigned> res;
  res.reserve(ks.size());
  for (auto k : ks) res.push_back(ps[k - 1]);
  return res;
}
