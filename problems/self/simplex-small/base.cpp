// 線形計画 (自作)。A の各行 a_i について a_i・x <= b_i、x >= 0 の下で c・x を最大化する。
//
// 入力: 1 行目に N M。続く M 行に A の各行 (N 個の数)、その次の行に b (M 個)、最後の行に c (N 個)。
// 提出は次を実装する。
//   SimplexAnswer run(const vector<vector<double>> &A, const vector<double> &b, const vector<double> &c);
//   status は 0 = 最適 (value が最適値)、1 = 実行不可能、2 = 非有界。
//
// 比べるのは NeoLibrary の simplex (2 段階法、Dantzig の規則) と、人工変数を 1 つ共有する詰めたタブローの
// 参照実装 (Dantzig の規則、固定の eps)。期待出力は参照実装が作る。
//
// seed ごとの中身 (gen.py と同じ)。
//   0: 見本。2 変数 2 制約で、最適値 25/3
//   1: 実行不可能 (x + y >= 3 と x + y <= 2)
//   2: 非有界 (x をいくらでも大きくできる)
//   3: b に負の成分があり、実行可能 (2 段階法が要る。最適値 6)
//   4: 退化 (b = 0 の行が並ぶ)
//   5: 最適解が複数 (最適な面の上でどれも最適)
//   6: 小数の係数
//   7: 最適値が負 (1 変数、b が負)
//   8: N = 120、M = 150 のランダム。c = A^T y (y >= 0) なので有界
//   9: N = 100、M = 200 のランダム (c もランダム。有界とは限らない)
//  10: 退化。N = M = 100 で b = 0、A は正。最適値 0
//  11: Klee-Minty の立方体 (N = 12)。最適値 5^12
//  12: 実行不可能 (N = 200、M = 100。a・x <= -10 と a・x >= 10 を並べる)
//  13: 非有界 (N = 200、M = 150。A <= 0、b >= 0、c > 0)
//  14: 見本の b を 10^9 倍 (A と c は小さいまま)。最適値は 25/3 * 10^9
//  15: 見本の c を 10^9 倍 (A と b は小さいまま)。最適値は 25/3 * 10^9
//  16: 見本の b と c を 10^9 倍。最適値は 25/3 * 10^18
//  17: 見本の行ごとに係数の大きさを変える (行 0 は 10^6 倍、行 1 は 10^-1 倍。b も同じ倍率)。
//      実行可能領域は見本と同じなので最適値は 25/3
//  18: seed 3 (b に負の成分) の b を 10^9 倍。最適値は 6 * 10^9
//  19: seed 1 (実行不可能) の b を 10^9 倍。実行不可能のまま
//  20: Klee-Minty の立方体 (N = 14)。最適値は 5^14
//  21: seed 2 (非有界) の c を 10^9 倍。非有界のまま
#include "pj.hpp"

// status: 0 = 最適 (value は最適値)、1 = 実行不可能、2 = 非有界。
struct SimplexAnswer {
  int status;
  double value;
};

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  vector<vector<double>> A(m, vector<double>(n));
  for (int i = 0; i < m; ++i)
    for (int j = 0; j < n; ++j) must_scan(scanf("%lf", &A[i][j]), 1);
  vector<double> b(m), c(n);
  for (auto &x : b) must_scan(scanf("%lf", &x), 1);
  for (auto &x : c) must_scan(scanf("%lf", &x), 1);

  auto t0 = chrono::steady_clock::now();
  const SimplexAnswer ans = run(A, b, c);
  auto t1 = chrono::steady_clock::now();

  if (ans.status == 0) printf("%.10f\n", ans.value);
  else if (ans.status == 1) printf("infeasible\n");
  else printf("unbounded\n");

  report_metrics(
      (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
