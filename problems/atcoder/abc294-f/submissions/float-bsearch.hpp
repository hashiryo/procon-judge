#pragma once
#include "common.hpp"
// 浮動小数の二分探索。濃度の閾値 x を [0, 1] で 60 回二分する。
// 各回の判定は f_i = A_i - x (A_i + B_i) と g_j = C_j - x (C_j + D_j) を並べ替えてしゅくとりで数える。
struct Solver {
  int n, m;
  long long k;
  std::vector<long long> A, ABsum, C, CDsum;
  mutable std::vector<double> f, g;
  double ans = 0;

  Solver(int n_, int m_, long long k_, const std::vector<std::array<int, 2>> &ab,
         const std::vector<std::array<int, 2>> &cd)
      : n(n_), m(m_), k(k_), A(n_), ABsum(n_), C(m_), CDsum(m_), f(n_), g(m_) {
    for (int i = 0; i < n; ++i) A[i] = ab[i][0], ABsum[i] = ab[i][0] + ab[i][1];
    for (int j = 0; j < m; ++j) C[j] = cd[j][0], CDsum[j] = cd[j][0] + cd[j][1];
  }

  void run() {
    double lo = 0, hi = 1;
    for (int it = 0; it < 60; ++it) {
      const double mid = (lo + hi) * 0.5;
      for (int i = 0; i < n; ++i) f[i] = (double)A[i] - mid * (double)ABsum[i];
      for (int j = 0; j < m; ++j) g[j] = (double)C[j] - mid * (double)CDsum[j];
      std::sort(f.begin(), f.end());
      std::sort(g.begin(), g.end());
      long long cnt = 0;
      int t = m;
      for (int i = 0; i < n; ++i) {
        while (t > 0 && f[i] + g[t - 1] >= 0) --t;
        cnt += m - t;
        if (cnt >= k) break;
      }
      if (cnt >= k)
        lo = mid;
      else
        hi = mid;
    }
    ans = 100.0 * (lo + hi) * 0.5;
  }

  double answer() const { return ans; }
};
