// https://judge.yosupo.jp/problem/range_kth_smallest
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<int> &a, const vector<array<int, 3>> &qs);  // {l, r, k}
//     void run();                          // ここだけ測る。問いをまとめて処理する
//     const vector<int> &answer() const;   // 問いの順に q 個
//   };
//
// 問いを計測区間の前にまとめて渡す。全体二分 (並列二分探索) のように、問いをまとめて処理する実装を
// 比べるための問題。1 つずつ問いを渡す yosupo-range-kth-smallest とは別の問題にしてあり、テストデータは
// 同じものを使う。N, Q は 2 * 10^5 以下、a_i は 0 以上 10^9 以下。設計は algo-notes の
// notes/wavelet-matrix.md と notes/offline-tools.md。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, q;
  must_scan(scanf("%d %d", &n, &q), 2);
  vector<int> a(n);
  for (auto &x : a) must_scan(scanf("%d", &x), 1);
  vector<array<int, 3>> qs(q);
  for (auto &e : qs) must_scan(scanf("%d %d %d", &e[0], &e[1], &e[2]), 3);

  Solver sol(n, a, qs);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  print_all(sol.answer());

  // 出力の整形まで含めたピークを読みたいので、計測値は最後に出す。
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
