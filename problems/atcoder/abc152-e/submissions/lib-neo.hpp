#pragma once
#include <vector>
#include "neo/algo/compute/nt/factorize.hpp"
#include "neo/base/core/algebra/ZMod.hpp"

// NeoLibrary の factorize_pairs で各 A_i を分解し、素数ごとの最大の指数で lcm を
// ZMod<10^9+7> で作る。答えは Σ lcm / A_i = lcm * Σ A_i^{-1} で、A_i <= 10^6 < 10^9+7
// なので逆元は ZMod の inv() で取れる。
inline long long run(const std::vector<unsigned long long>& a) {
  using Mint = ZMod<1000000007>;
  constexpr int LIM = 1000000;
  std::vector<int> mx(LIM + 1);
  for (unsigned long long x : a)
    for (auto [p, e] : factorize_pairs(x))
      if (mx[p] < e) mx[p] = e;
  Mint lcm = 1;
  for (int p = 2; p <= LIM; ++p)
    if (mx[p]) lcm *= Mint(p).pow((unsigned long long)mx[p]);
  Mint sum = 0;
  for (unsigned long long x : a) sum += Mint(x).inv();
  return (lcm * sum).val();
}
