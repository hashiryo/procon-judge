#pragma once
#include <algorithm>
// 参照実装。濃度の閾値 x を long double で [0, 1] に 80 回二分し、各回で
// 高橋君の f_i = A_i - x (A_i + B_i) と青木君の g_j = C_j - x (C_j + D_j) を並べ替えて
// しゅくとりで f_i + g_j >= 0 の組を数える。sb_search を使わない別の計算。
// 愚直解 (brute.hpp) と小さい入力で突き合わせる。
struct Solver {
  int n, m;
  long long k;
  std::vector<long long> A, ABsum, C, CDsum;
  mutable std::vector<long double> f, g;
  double ans = 0;

  Solver(int n_, int m_, long long k_, const std::vector<std::array<int, 2>> &ab,
         const std::vector<std::array<int, 2>> &cd)
      : n(n_), m(m_), k(k_), A(n_), ABsum(n_), C(m_), CDsum(m_), f(n_), g(m_) {
    for (int i = 0; i < n; ++i) A[i] = ab[i][0], ABsum[i] = ab[i][0] + ab[i][1];
    for (int j = 0; j < m; ++j) C[j] = cd[j][0], CDsum[j] = cd[j][0] + cd[j][1];
  }

  void run() {
    long double lo = 0, hi = 1;
    for (int it = 0; it < 80; ++it) {
      const long double mid = (lo + hi) / 2;
      for (int i = 0; i < n; ++i) f[i] = (long double)A[i] - mid * (long double)ABsum[i];
      for (int j = 0; j < m; ++j) g[j] = (long double)C[j] - mid * (long double)CDsum[j];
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
    ans = (double)(100 * (lo + hi) / 2);
  }

  double answer() const { return ans; }
};
