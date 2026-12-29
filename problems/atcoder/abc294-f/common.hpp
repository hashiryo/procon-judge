#pragma once
#include <algorithm>
#include <array>
#include <utility>
#include <vector>
// 砂糖水の混合の問題で提出が共有する部品。
// 高橋君の i 番目は砂糖 A_i グラムと水 B_i グラム、青木君の j 番目は砂糖 C_j グラムと水 D_j グラム。
// 混ぜた濃度 (分子 (A_i + C_j)、分母 (A_i + B_i + C_j + D_j)) が a/b 以上になる組の数を数える。
// 条件 b (A_i + C_j) >= a (A_i + B_i + C_j + D_j) は、f_i = b A_i - a (A_i + B_i)、
// g_j = b C_j - a (C_j + D_j) として f_i + g_j >= 0 になる。
// f と g を並べ替えて、しゅくとりでその組の数を数える。
struct SugarWaterBase {
  int n, m;
  long long k;
  std::vector<long long> A, ABsum, C, CDsum;
  mutable std::vector<long long> f, g;
  unsigned long long den_bound = 0;  // 混ぜたときの分母の最大 (max(A_i + B_i) + max(C_j + D_j))

  SugarWaterBase(int n_, int m_, long long k_, const std::vector<std::array<int, 2>> &ab,
                 const std::vector<std::array<int, 2>> &cd)
      : n(n_), m(m_), k(k_), A(n_), ABsum(n_), C(m_), CDsum(m_), f(n_), g(m_) {
    long long max_ab = 0, max_cd = 0;
    for (int i = 0; i < n; ++i) {
      A[i] = ab[i][0], ABsum[i] = ab[i][0] + ab[i][1];
      if (ABsum[i] > max_ab) max_ab = ABsum[i];
    }
    for (int j = 0; j < m; ++j) {
      C[j] = cd[j][0], CDsum[j] = cd[j][0] + cd[j][1];
      if (CDsum[j] > max_cd) max_cd = CDsum[j];
    }
    den_bound = (unsigned long long)(max_ab + max_cd);
  }

  // 濃度が a/b 以上の組が K 組以上あるなら真。a と b は b <= den_bound の正の整数。
  bool operator()(unsigned long long a, unsigned long long b) const {
    const long long aa = (long long)a, bb = (long long)b;
    for (int i = 0; i < n; ++i) f[i] = bb * A[i] - aa * ABsum[i];
    for (int j = 0; j < m; ++j) g[j] = bb * C[j] - aa * CDsum[j];
    std::sort(f.begin(), f.end());
    std::sort(g.begin(), g.end());
    long long cnt = 0;
    int t = m;
    for (int i = 0; i < n; ++i) {
      while (t > 0 && f[i] + g[t - 1] >= 0) --t;
      cnt += m - t;
      if (cnt >= k) return true;
    }
    return false;
  }
};
