#pragma once
// k×k (2 <= k <= 5) のマス目に 0..R の整数を置き、どの 2×2 の和も s にする置き方の数を、(R, s) の区分多項式で求める (SPOJ GRIDSUM1〜3 の共通部分)。
// 1 行目を決めると、ほかの行は互いに独立に決まる。制約の行列は network 行列なので、数は区間 c R <= s <= (c + 1) R ごとに
// (u, v) = (s - c R, R - u) の 2k - 1 次の多項式になる。小さい (u, v) で数えた値の前進差分を、二項係数 C(u, i) C(v, j) の係数にする。
#include <algorithm>

struct GridSumCount {
  int k, d;
  long long a[4][10][10] = {};

  explicit GridSumCount(int k) : k(k), d(2 * k - 1) {
    for (int c = 0; c < 4; ++c) {
      long long f[10][10] = {};
      for (int u = 0; u <= d; ++u)
        for (int v = 0; u + v <= d; ++v) f[u][v] = count_small(u + v, c * (u + v) + u);
      for (int i = 1; i <= d; ++i)
        for (int u = d; u >= i; --u)
          for (int v = 0; u + v <= d; ++v) f[u][v] -= f[u - 1][v];
      for (int j = 1; j <= d; ++j)
        for (int v = d; v >= j; --v)
          for (int u = 0; u + v <= d; ++u) f[u][v] -= f[u][v - 1];
      for (int i = 0; i <= d; ++i)
        for (int j = 0; i + j <= d; ++j) a[c][i][j] = f[i][j];
    }
  }

  // 1 行目 q を全部試す。偶数番目の行と奇数番目の行は、行の先頭の値の取れる範囲の幅がそれぞれ決まる。
  long long count_small(int R, int s) const {
    long long total = 0;
    int q[5] = {};
    for (;;) {
      const int e = q[0];
      int mnE = 1 << 29, mxE = -(1 << 29), mnO = 1 << 29, mxO = -(1 << 29);
      for (int j = 1; j < k; ++j) {
        if (j % 2 == 0) mnE = std::min(mnE, q[j] - e), mxE = std::max(mxE, q[j] - e);
        else mnO = std::min(mnO, q[j] + e), mxO = std::max(mxO, q[j] + e);
      }
      const long long even = std::max(0, std::min({R, R - mxE, mnO}) - std::max({0, -mnE, mxO - R}) + 1);
      const long long odd = std::max(0, std::min({R, R + mnE, s - mxO}) - std::max({0, mxE, s - mnO - R}) + 1);
      long long w = 1;
      for (int i = 1; i < k; ++i) w *= i % 2 ? odd : even;
      total += w;
      int i = 0;
      while (i < k && ++q[i] > R) q[i++] = 0;
      if (i == k) break;
    }
    return total;
  }

  // binom(n, r) と足し込みを呼ぶ側が決めて、答えを f(a[c][i][j], C(u, i), C(v, j)) の和として作る。
  // s が [0, 4R] の外なら呼ばない。R = 0 (s = 0) は呼ぶ側で 1 とする。
  template <class F> void for_each_term(long long R, long long s, F f) const {
    const int c = (int)std::min<long long>(3, s / R);
    const long long u = s - c * R, v = R - u;
    for (int i = 0; i <= d; ++i)
      for (int j = 0; i + j <= d; ++j)
        if (a[c][i][j]) f(a[c][i][j], u, i, v, j);
  }
};
