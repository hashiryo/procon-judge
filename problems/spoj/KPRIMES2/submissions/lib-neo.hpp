#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

#include "neo/base/core/nt/enumerate_primes.hpp"

// NeoLibrary の enumerate_primes で、問いの最大の k に対する上限まで篩い、k 番目を引く。
// k >= 6 では p_k < k (ln k + ln ln k) が成り立つ (Rosser の評価) ので、その上限を渡す。
// 5×10^7 番目までなら上限は 10^9 の少し上になり、篩の大きさとメモリがそのまま出る。
// 集めた数が足りなければ上限を 2 倍して篩い直す。
inline std::vector<unsigned> run(const std::vector<unsigned> &ks) {
  unsigned need = 0;
  for (auto k : ks) need = std::max(need, k);
  unsigned long long bound =
      need < 6 ? 15
               : (unsigned long long)((double)need
                                      * (std::log((double)need) + std::log(std::log((double)need))))
                     + 10;
  std::vector<unsigned> ps;
  for (;;) {
    ps = enumerate_primes((unsigned)bound);
    if (ps.size() >= need) break;
    bound *= 2;
  }
  std::vector<unsigned> res;
  res.reserve(ks.size());
  for (auto k : ks) res.push_back(ps[k - 1]);
  return res;
}
