#pragma once
// NeoLibrary の reeds_sloane を使う。
// R_i = Σ_{k <= K} C(n, k) i^k (K = min(p, n - 1)) は i の K 次の多項式なので、法 2^32 でも長さ K + 1 の線形漸化式に従う。
// 最初の 2(K + 1) 項を Horner 法で作り、reeds_sloane で最短の漸化式を求めて、残りの項を漸化式で伸ばす。
// C(n, k) mod 2^32 は、分子と分母の 2 の指数を数え、奇数の部分は inv_mod で逆元を掛ける。
#include <algorithm>
#include "neo/algo/compute/poly/reeds_sloane.hpp"
#include "neo/base/core/nt/inv_gcd.hpp"

struct Solver {
  const u32 n, p, q;
  u32 ans = 0;
  Solver(u32 n, u32 p, u32 q) : n(n), p(p), q(q) {}

  void run() {
    const int K = min(p, n - 1);
    vector<u32> C(K + 1, 1);
    u32 odd = 1;
    int two = 0;
    for (int k = 1; k <= K; ++k) {
      const u32 num = n - k + 1;
      two += __builtin_ctz(num) - __builtin_ctz(k);
      odd *= (num >> __builtin_ctz(num)) * u32(inv_mod<u64>(k >> __builtin_ctz(k), 1ull << 32));
      C[k] = two >= 32 ? 0 : odd << two;
    }
    const u32 len = 2 * (K + 1);
    vector<u32> r(max(q, len));
    for (u32 i = 0; i < len; ++i) {
      u32 v = 0;
      for (int k = K; k >= 0; --k) v = v * (i + 1) + C[k];
      r[i] = v;
    }
    if (q > len) {
      const vector<u64> c = reeds_sloane(vector<u64>(r.begin(), r.begin() + len), u64(1) << 32);
      const int d = c.size();
      vector<u32> rc(d);
      for (int j = 0; j < d; ++j) rc[j] = c[d - 1 - j];
      for (u32 i = len; i < q; ++i) {
        u32 v = 0;
        for (int j = 0; j < d; ++j) v += rc[j] * r[i - d + j];
        r[i] = v;
      }
    }
    for (u32 i = 0; i < q; ++i) ans ^= (i + 1) * r[i];
  }

  u32 answer() const { return ans; }
};
