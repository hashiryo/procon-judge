#pragma once
#include "neo/algo/compute/nt/order_fp.hpp"

// Σ_{i=0}^N n^i が P で割り切れる正整数 n があるか。
// n = 1 のときは和が N+1 なので、P | N+1 のときだけ成り立つ。
// n ≠ 1 のときは和が (n^{N+1} - 1)/(n - 1) なので、n^{N+1} = 1 かつ n ≠ 1 の元があるか、
// すなわち gcd(N+1, P-1) > 1 かを見る。P-1 の素因数は OrderFp の factors で取れる。
inline bool run(unsigned long long n, unsigned long long p) {
  const unsigned long long m = n + 1;
  if (m % p == 0) return true;
  OrderFp ord(p);
  for (auto [q, e] : ord.factors())
    if (m % q == 0) return true;
  return false;
}
