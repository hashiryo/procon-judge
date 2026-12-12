#pragma once
#include <algorithm>
#include <cstddef>
#include <unordered_map>
#include <vector>

#include "neo/base/core/nt/multiplicative_table.hpp"
#include "neo/base/core/nt/quotient.hpp"

// NeoLibrary の totient_table で Φ の篩を L = 2×10^7 まで作り、商の区間は
// for_each_quotient で回す提出。
// G(N) = Σ_{d=1}^{N} d Φ(⌊N/d⌋) - N(N+1)/2 で、Φ の値は ⌊N/d⌋ が同じになる d の区間ごとに
// まとめる。L より大きい Φ(q) を商の列の上でまとめて作る口は NeoLibrary に無いので、
// Φ(v) = T(v) - Σ_{d=2}^{v} Φ(⌊v/d⌋) を提出の中でメモしながら求める。
namespace luogu_sp19985_neo_internal {
using u64 = unsigned long long;
using u128 = unsigned __int128;

inline u128 tri(u64 n) { return (u128)n * (n + 1) / 2; }
}  // namespace luogu_sp19985_neo_internal

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  using namespace luogu_sp19985_neo_internal;
  u64 N = 0;
  for (auto n : ns) N = std::max(N, n);
  const u64 L = std::min<u64>(N, 20000000);
  std::vector<u64> pre;
  {
    const std::vector<int> phi = totient_table<int>((int)L);
    pre.assign(L + 1, 0);
    for (u64 i = 1; i <= L; ++i) pre[i] = pre[i - 1] + (u64)phi[i];
  }
  std::unordered_map<u64, u128> memo;
  auto phi_sum = [&](auto &&self, u64 v) -> u128 {
    if (v <= L) return pre[v];
    const auto it = memo.find(v);
    if (it != memo.end()) return it->second;
    u128 s = tri(v);
    for_each_quotient(v, [&](u64 q, u64 l, u64 r) {
      if (r <= 1) return;  // d = 1 の区間
      s -= (u128)(r - l) * self(self, q);
    });
    memo.emplace(v, s);
    return s;
  };
  std::vector<u64> res;
  res.reserve(ns.size());
  for (auto n : ns) {
    u128 g = 0;
    for_each_quotient(n, [&](u64 q, u64 l, u64 r) { g += phi_sum(phi_sum, q) * (tri(r) - tri(l)); });
    g -= tri(n);
    res.push_back((u64)g);
  }
  return res;
}
