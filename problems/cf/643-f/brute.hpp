#pragma once
// 愚直解。C(n, k) はパスカルの三角形で作り、i^k は掛け算を繰り返して足す。n が小さいときだけ解ける。
#include <algorithm>

struct Solver {
  const u32 n, p, q;
  u32 ans = 0;
  Solver(u32 n, u32 p, u32 q) : n(n), p(p), q(q) {}

  void run() {
    vector<u32> row(1, 1);
    for (u32 m = 1; m <= n; ++m) {
      vector<u32> next(m + 1, 1);
      for (u32 k = 1; k < m; ++k) next[k] = row[k - 1] + row[k];
      row = next;
    }
    for (u32 i = 1; i <= q; ++i) {
      u32 v = 0, pw = 1;
      for (u32 k = 0; k <= min(p, n - 1); ++k, pw *= i) v += row[k] * pw;
      ans ^= i * v;
    }
  }

  u32 answer() const { return ans; }
};
