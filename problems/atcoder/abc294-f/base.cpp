// https://atcoder.jp/contests/abc294/tasks/abc294_f (ABC 294 F「Sugar Water 2」)
//
// 高橋君の N 本の砂糖水 (砂糖 A_i グラム、水 B_i グラム) と、青木君の M 本の砂糖水 (砂糖 C_j グラム、水 D_j グラム) がある。
// 1 本ずつ選んで混ぜた NM 通りの砂糖水のうち、濃度 (100 * (A_i + C_j) / (A_i + B_i + C_j + D_j) %) が
// 高い方から K 番目のものの濃度を答える。真の値との誤差 10^-9 までが正解。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, int m, long long k, const std::vector<std::array<int, 2>> &ab,
//            const std::vector<std::array<int, 2>> &cd);  // {砂糖, 水}。計測区間の外。
//     void run();                                         // ここだけ測る。
//     double answer() const;                              // 濃度 (%)
//   };
// テストデータは自作 (gen.py)。AtCoder はテストケースを公開していない。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo-search.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m;
  long long k;
  must_scan(scanf("%d %d %lld", &n, &m, &k), 3);
  vector<array<int, 2>> ab(n), cd(m);
  for (auto &e : ab) must_scan(scanf("%d %d", &e[0], &e[1]), 2);
  for (auto &e : cd) must_scan(scanf("%d %d", &e[0], &e[1]), 2);

  Solver sol(n, m, k, ab, cd);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  printf("%.15f\n", sol.answer());
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
