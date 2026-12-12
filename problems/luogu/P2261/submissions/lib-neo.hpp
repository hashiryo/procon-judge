#pragma once
#include "neo/base/core/nt/quotient.hpp"

// NeoLibrary の quotient.hpp の for_each_quotient(k) が渡す、⌊k/i⌋ が変わらない i の区間ごとに
// Σ i をまとめる提出。Σ_{i=1}^{n} (k mod i) = n k - Σ_{i=1}^{K} i ⌊k/i⌋、K = min(n, k) で、
// i > k の項は k mod i = k として n k の側に入っている。
inline unsigned long long run(unsigned long long n, unsigned long long k) {
  unsigned __int128 s = 0;
  for_each_quotient(k, [&](unsigned long long q, unsigned long long l, unsigned long long r) {
    const unsigned long long hi = r < n ? r : n;  // 区間 (l, r] を i <= K で切る
    if (l >= hi) return;
    s += (unsigned __int128)q * (unsigned __int128)(l + 1 + hi) * (hi - l) / 2;
  });
  return n * k - (unsigned long long)s;
}
