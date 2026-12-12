#pragma once
#include <algorithm>
#include <cstddef>
#include <unordered_map>
#include <vector>

// 期待出力を作る参照実装。G(N) = Σ_{d=1}^{N} d (Φ(⌊N/d⌋) - 1)
// = Σ_{d=1}^{N} d Φ(⌊N/d⌋) - N(N+1)/2 で、Φ の値は ⌊N/d⌋ が同じになる d の区間ごとに
// まとめる。Φ は L = min(最大の N, 2×10^7) まで線形篩で作り、その先は
// Φ(v) = T(v) - Σ_{d=2}^{v} Φ(⌊v/d⌋) を商の区間でまとめてメモしながら求める。
namespace luogu_sp19985_internal {
using u64 = unsigned long long;
using u128 = unsigned __int128;

// T(n) = n(n+1)/2。
inline u128 tri(u64 n) { return (u128)n * (n + 1) / 2; }

// 篩の上限と、L より大きい Φ のメモ。
struct TotientSumQuotient {
  u64 L = 0;
  std::vector<u64> pre;  // pre[i] = Φ(i)、i <= L
  std::unordered_map<u64, u128> memo;

  void build(u64 Nmax) {
    L = std::min<u64>(Nmax, 20000000);
    std::vector<unsigned> phi(L + 1), primes;
    std::vector<char> comp(L + 1, 0);
    if (L >= 1) phi[1] = 1;
    for (u64 i = 2; i <= L; ++i) {
      if (!comp[i]) primes.push_back((unsigned)i), phi[i] = (unsigned)i - 1;
      for (unsigned p : primes) {
        const u64 v = i * (u64)p;
        if (v > L) break;
        comp[v] = 1;
        if (i % p == 0) {
          phi[v] = phi[i] * p;
          break;
        }
        phi[v] = phi[i] * (p - 1);
      }
    }
    pre.assign(L + 1, 0);
    for (u64 i = 1; i <= L; ++i) pre[i] = pre[i - 1] + (u64)phi[i];
  }

  // Φ(v)。
  u128 phi_sum(u64 v) {
    if (v <= L) return pre[v];
    const auto it = memo.find(v);
    if (it != memo.end()) return it->second;
    u128 s = tri(v);
    for (u64 l = 2, r; l <= v; l = r + 1) {
      const u64 q = v / l;
      r = v / q;
      s -= (u128)(r - l + 1) * phi_sum(q);
    }
    memo.emplace(v, s);
    return s;
  }

  u64 answer(u64 n) {
    if (!n) return 0;
    u128 g = 0;
    for (u64 l = 1, r; l <= n; l = r + 1) {
      const u64 q = n / l;
      r = n / q;
      g += phi_sum(q) * (tri(r) - tri(l - 1));
    }
    g -= tri(n);
    return (u64)g;
  }
};
}  // namespace luogu_sp19985_internal

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  using namespace luogu_sp19985_internal;
  u64 N = 0;
  for (auto n : ns) N = std::max(N, n);
  TotientSumQuotient ts;
  ts.build(N);
  std::vector<u64> res;
  res.reserve(ns.size());
  for (auto n : ns) res.push_back(ts.answer(n));
  return res;
}
