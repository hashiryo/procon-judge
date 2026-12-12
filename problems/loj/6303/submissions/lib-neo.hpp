#pragma once
#include <array>
#include <utility>
#include <vector>
#include "neo/algo/compute/nt/factorize.hpp"

// k^x が n! を割り切る最大の x。k = ∏ p_i^{e_i} と分解すると、x = min_i floor(v_{p_i}(n!) / e_i)。
// v_p(n!) は Legendre の式 Σ_{j>=1} floor(n / p^j)。分解は NeoLibrary の factorize_pairs。
namespace loj6303_neolib {
using u64 = unsigned long long;

inline u64 legendre(u64 n, u64 p) {
  u64 v = 0;
  for (u64 d = p; d <= n;) {
    v += n / d;
    if (d > n / p) break;
    d *= p;
  }
  return v;
}
}  // namespace loj6303_neolib

inline std::vector<unsigned long long> run(const std::vector<std::array<unsigned long long, 2>>& qs) {
  using namespace loj6303_neolib;
  std::vector<unsigned long long> out;
  out.reserve(qs.size());
  for (const auto& q : qs) {
    u64 x = ~0ull;
    for (auto [p, e] : factorize_pairs(q[1])) {
      const u64 v = legendre(q[0], p) / (u64)e;
      if (v < x) x = v;
    }
    out.push_back(x);
  }
  return out;
}
