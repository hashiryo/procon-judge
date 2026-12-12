#pragma once
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/factorial.hpp"

// 答えは 2^n - 1 - C(n, a) - C(n, b)。n < 10^9+7 なので、C(n, k) は
// Π_{i=0}^{k-1} (n - i) / k! で出せる。Factorial<ZMod<10^9+7>> は k (<= 2*10^5) までの
// 階乗の表だけを作り、finv(k) で割る。2^n は ZMod の pow。
inline long long run(long long n, long long a, long long b) {
  using Mint = ZMod<1000000007>;
  Factorial<Mint> fac((int)b);
  auto comb = [&](long long k) {
    if (k < 0 || n < k) return Mint(0);
    Mint num = 1;
    for (long long i = 0; i < k; ++i) num *= Mint(n - i);
    return num * fac.finv((int)k);
  };
  Mint ans = Mint(2).pow((unsigned long long)n) - 1 - comb(a) - comb(b);
  return ans.val();
}
