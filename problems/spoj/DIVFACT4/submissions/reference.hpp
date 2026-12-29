#pragma once
// 参照実装。NeoLibrary を読まないので、ライブラリを直しても期待出力は変わらない。
// π の値を Lucy の篩 (⌊N/i⌋ の値の上) で数え、p > √N は v_p = ⌊N/p⌋ の値ごとにまとめる。
#include <algorithm>
#include <cmath>

struct Solver {
  const vector<array<u64, 2>> &queries;
  vector<u64> ans;
  Solver(const vector<array<u64, 2>> &queries) : queries(queries) {}

  static u64 mul(u64 a, u64 b, u64 m) { return (unsigned __int128)a * b % m; }
  static u64 power(u64 b, u64 e, u64 m) {
    u64 r = 1 % m;
    for (b %= m; e; e >>= 1, b = mul(b, b, m))
      if (e & 1) r = mul(r, b, m);
    return r;
  }

  static u64 solve(u64 n, u64 mod) {
    if (n < 2) return 1 % mod;
    u64 r = sqrtl((long double)n);
    while (r * r > n) --r;
    while ((r + 1) * (r + 1) <= n) ++r;
    // small[i] = π(i) (i <= r)、large[i] = π(n / i) (i <= r)。
    vector<u64> small(r + 1), large(r + 1);
    for (u64 i = 1; i <= r; ++i) small[i] = i - 1, large[i] = n / i - 1;
    u64 res = 1 % mod;
    for (u64 p = 2; p <= r; ++p) {
      if (small[p] == small[p - 1]) continue;
      u64 v = 0;
      for (u64 x = n / p; x; x /= p) v += x;
      res = mul(res, v + 1, mod);
      const u64 below = small[p - 1], sq = p * p;
      for (u64 i = 1; i <= r && n / i >= sq; ++i) {
        const u64 d = i * p;
        large[i] -= (d <= r ? large[d] : small[n / d]) - below;
      }
      for (u64 v2 = r; v2 >= sq; --v2) small[v2] -= small[v2 / p] - below;
    }
    for (u64 q = 1; q <= n / (r + 1); ++q) {
      const u64 hi = large[q];
      const u64 next = n / (q + 1);
      const u64 lo = next > r ? large[q + 1] : small[r];
      if (hi > lo) res = mul(res, power(q + 1, hi - lo, mod), mod);
    }
    return res;
  }

  void run() {
    for (const auto &[n, mod] : queries) ans.push_back(solve(n, mod));
  }

  const vector<u64> &answer() const { return ans; }
};
