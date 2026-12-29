#pragma once
// 愚直解。原始的な組 (m^2 - n^2, 2mn, m^2 + n^2) をすべて作り、倍数の個数を足す。N が小さいときだけ解ける。
#include <numeric>

struct Solver {
  const u64 n;
  u64 ans = 0;
  Solver(u64 n) : n(n) {}

  void run() {
    for (u64 m = 2; m * m < n; ++m)
      for (u64 k = 1 + m % 2; k < m && m * m + k * k <= n; k += 2)
        if (gcd(m, k) == 1) ans += n / (m * m + k * k);
  }

  u64 answer() const { return ans; }
};
