#pragma once
#include <array>
#include <utility>
#include <vector>
#include "neo/algo/compute/nt/factorize.hpp"
#include "neo/base/core/nt/chinese_remainder.hpp"
#include "neo/base/core/nt/factorial_mod_prime_power.hpp"

// N! mod M (M は合成数でもよい)。M の素数べき q = p^e ごとに N! mod q を
// NeoLibrary の factorial_mod_prime_power で出して、chinese_remainder で束ねる。
namespace yuki109_neolib {
using u64 = unsigned long long;

inline u64 solve(u64 n, u64 m) {
  if (m == 1) return 0;
  const auto fac = factorize_pairs(m);
  std::vector<u64> r, mods;
  r.reserve(fac.size()), mods.reserve(fac.size());
  for (auto [p, e] : fac) {
    u64 q = 1;
    for (int i = 0; i < e; ++i) q *= p;
    mods.push_back(q);
    r.push_back(factorial_mod_prime_power(n, p, e));
  }
  const auto res = chinese_remainder(r.data(), mods.data(), (int)r.size());
  return res ? res->first : 0;  // 法は互いに素なので解は必ずある
}
}  // namespace yuki109_neolib

inline std::vector<unsigned long long> run(const std::vector<std::array<unsigned long long, 2>>& qs) {
  std::vector<unsigned long long> out;
  out.reserve(qs.size());
  for (const auto& e : qs) out.push_back(yuki109_neolib::solve(e[0], e[1]));
  return out;
}
