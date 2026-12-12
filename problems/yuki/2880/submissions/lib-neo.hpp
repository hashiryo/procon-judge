#pragma once
#include "neo/base/core/nt/quotient.hpp"

// NeoLibrary の quotient.hpp の for_each_quotient(x) を使う提出。x = 1..n のそれぞれで
//   f(x) = Σ_{i=1}^{m} (x mod i) = m x - Σ_{i=1}^{L} i ⌊x/i⌋,  L = min(x, m)
// を出し、最大を取る。⌊x/i⌋ が変わらない区間ごとに Σ i をまとめる。i > L の項は
// (x mod i) = x として m x の側に入っている。
inline unsigned long long run(unsigned long long n, unsigned long long m) {
  using u64 = unsigned long long;
  u64 best = 0;
  for (u64 x = 1; x <= n; ++x) {
    const u64 L = x < m ? x : m;
    u64 s = 0;  // Σ_{i<=L} i ⌊x/i⌋
    for_each_quotient(x, [&](u64 q, u64 l, u64 r) {
      const u64 hi = r < L ? r : L;  // 区間 (l, r] を i <= L で切る
      if (l >= hi) return;
      s += q * ((l + 1 + hi) * (hi - l) / 2);
    });
    const u64 f = m * x - s;
    if (f > best) best = f;
  }
  return best;
}
