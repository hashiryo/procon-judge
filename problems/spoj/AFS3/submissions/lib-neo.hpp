#pragma once
#include <vector>
#include "neo/base/core/nt/quotient.hpp"
// NeoLibrary の enumerate_quotients で ⌊n/i⌋ が同じ区間をまとめ、
// Σ_{x<=n} x⌊n/x⌋ = Σ_{区間 (l, r], 商 q} q·(T(r) - T(l)) を出す O(√n)。
// enumerate_quotients は N < 2^53 まで (区間の端を double で出す)。AFS3 の N は 2^63 まで
// なので、2^53 以上は同じ区間の列挙を提出の中で整数の割り算で書く。
namespace afs3_quot {
using u64 = unsigned long long;
using u128 = unsigned __int128;
[[gnu::always_inline]] inline u128 tri(u64 a) { return (u128)a * (a + 1) / 2; }
inline u128 sigma_sum(u64 n) {
  u128 s = 0;
  if (n < (1ull << 53)) {
    for (auto [q, l, r] : enumerate_quotients(n)) s += (u128)q * (tri(r) - tri(l));
    return s;
  }
  for (u64 l = 1; l <= n;) {
    const u64 q = n / l, r = n / q;
    s += (u128)q * (tri(r) - tri(l - 1));
    l = r + 1;
  }
  return s;
}
}
inline std::vector<unsigned __int128> run(const std::vector<unsigned long long> &ns) {
  std::vector<unsigned __int128> r(ns.size());
  for (std::size_t i = 0; i < ns.size(); ++i)
    r[i] = afs3_quot::sigma_sum(ns[i]) - afs3_quot::tri(ns[i]);
  return r;
}
