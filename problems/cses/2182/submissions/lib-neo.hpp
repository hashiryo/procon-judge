#pragma once
#include <array>
#include <cstddef>
#include <vector>

#include "neo/base/core/nt/mod64.hpp"

// NeoLibrary の pow_mod (mod64.hpp、128 bit の積を 1 回の割り算で還元する累乗) だけで、
// 約数の個数・総和・総積の式を出す。
namespace cses2182_neo {
using u64 = unsigned long long;
using u128 = unsigned __int128;
inline constexpr u64 MOD = 1000000007ull;

inline u64 pm(u64 a, u64 e) { return pow_mod(a, e, MOD); }
}  // namespace cses2182_neo

inline std::array<unsigned long long, 3> run(const std::vector<unsigned long long> &xs,
                                             const std::vector<unsigned long long> &ks) {
  using namespace cses2182_neo;
  const u64 PM = MOD - 1;
  u64 count = 1, sum = 1, prod_base = 1, c_even = 1, c_odd = 1, nmod = 1;
  for (std::size_t i = 0; i < xs.size(); ++i) {
    const u64 x = xs[i], k = ks[i];
    count = (u64)((u128)count * ((k + 1) % MOD) % MOD);
    sum = (u64)((u128)sum * ((pm(x, k + 1) + MOD - 1) % MOD) % MOD * pm(x - 1, MOD - 2) % MOD);
    nmod = (u64)((u128)nmod * pm(x, k) % MOD);
    prod_base = (u64)((u128)prod_base * pm(x, k / 2) % MOD);
    c_even = (u64)((u128)c_even * ((k + 1) % (2 * PM)) % (2 * PM));
    c_odd = (u64)((u128)c_odd * ((k + 1) % PM) % PM);
  }
  const u64 prod = c_even % 2 == 0 ? pm(nmod, c_even / 2) : pm(prod_base, c_odd);
  return {count, sum, prod};
}
