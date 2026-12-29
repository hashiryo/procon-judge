#pragma once
// 参照実装。NeoLibrary を読まないので、ライブラリを直しても期待出力は変わらない。
// C(n, k) は分子 n - k + 1 .. n から分母 2 .. k の因数を gcd で削ってから掛け (逆元を使わない)、R_i は Horner 法で 1 つずつ求める。
#include <algorithm>
#include <numeric>

struct Solver {
  const u32 n, p, q;
  u32 ans = 0;
  Solver(u32 n, u32 p, u32 q) : n(n), p(p), q(q) {}

  void run() {
    const int K = min(p, n - 1);
    vector<u32> C(K + 1, 1);
    for (int k = 1; k <= K; ++k) {
      vector<u64> num(k);
      for (int j = 0; j < k; ++j) num[j] = n - j;
      for (int d = 2; d <= k; ++d) {
        u64 t = d;
        for (u64 &x : num) {
          const u64 g = gcd(x, t);
          x /= g, t /= g;
          if (t == 1) break;
        }
      }
      u32 v = 1;
      for (const u64 x : num) v *= u32(x);
      C[k] = v;
    }
    for (u32 i = 1; i <= q; ++i) {
      u32 v = 0;
      for (int k = K; k >= 0; --k) v = v * i + C[k];
      ans ^= i * v;
    }
  }

  u32 answer() const { return ans; }
};
