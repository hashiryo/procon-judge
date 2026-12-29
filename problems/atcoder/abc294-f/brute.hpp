#pragma once
// 愚直解。N * M 組の濃度 (A_i + C_j)/(A_i + B_i + C_j + D_j) を全部作り、K 番目に高いものを返す。
// N * M が 200000 を超える入力では答えを作らず -1 を返す。小さい入力 (gen.py の seed 1000 以上) 用。
#include <algorithm>
#include <array>
#include <vector>

struct Solver {
  int n, m;
  long long k;
  std::vector<std::array<int, 2>> ab, cd;
  double ans = -1;

  Solver(int n_, int m_, long long k_, const std::vector<std::array<int, 2>> &ab_,
         const std::vector<std::array<int, 2>> &cd_)
      : n(n_), m(m_), k(k_), ab(ab_), cd(cd_) {}

  void run() {
    if ((long long)n * m > 200000) return;
    struct Fr {
      long long p, q;
    };
    std::vector<Fr> v;
    v.reserve((size_t)n * m);
    for (int i = 0; i < n; ++i)
      for (int j = 0; j < m; ++j)
        v.push_back({(long long)ab[i][0] + cd[j][0],
                     (long long)ab[i][0] + ab[i][1] + cd[j][0] + cd[j][1]});
    std::sort(v.begin(), v.end(), [](const Fr &x, const Fr &y) { return x.p * y.q > y.p * x.q; });
    const Fr &f = v[k - 1];
    ans = 100.0 * (double)f.p / (double)f.q;
  }

  double answer() const { return ans; }
};
