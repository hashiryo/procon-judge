#pragma once

// 期待出力を作る参照実装。Σ_{i=1}^{n} (k mod i) = n k - Σ_{i=1}^{K} i ⌊k/i⌋ (K = min(n, k)) を、
// ⌊k/i⌋ が変わらない区間ごとに Σ i をまとめて足す。商の区間を素直に回す形で、区間の端は割り算で出す。
namespace luogu_p2261_internal {
using u64 = unsigned long long;
using u128 = unsigned __int128;
}  // namespace luogu_p2261_internal

inline unsigned long long run(unsigned long long n, unsigned long long k) {
  using namespace luogu_p2261_internal;
  const u64 K = n < k ? n : k;
  u128 s = 0;
  for (u64 l = 1, r; l <= K; l = r + 1) {
    const u64 q = k / l;
    r = k / q;
    if (r > K) r = K;
    s += (u128)q * (u128)(l + r) * (r - l + 1) / 2;
  }
  return n * k - (u64)s;
}
