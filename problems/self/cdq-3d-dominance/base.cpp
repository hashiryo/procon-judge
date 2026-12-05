// 3 次元の半順序。n 個の点 (x, y, z) と q 個の問い (X, Y, Z) を受け、問いごとに
// x <= X かつ y <= Y かつ z <= Z の点の数を答える。洛谷 P3810 (3 次元の半順序の典型) と同じ族を、
// 点ごとの f の分布ではなく、点を指定して数える形にしたもの。座標は 0 以上 10^9 以下、n, q は
// 2 * 10^5 以下。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<array<int, 3>> &pts, const vector<array<int, 3>> &qs);
//     void run();                         // ここだけ測る
//     const vector<int> &answer() const;  // 問いの順に q 個
//   };
//
// 点と問いをまとめて渡す。CDQ 分割統治 (neo/base/engine/query/cdq.hpp) と、x で並べて 2 次元の
// Fenwick 木を使う実装を同じ束で比べる。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, q;
  must_scan(scanf("%d %d", &n, &q), 2);
  vector<array<int, 3>> pts(n), qs(q);
  for (auto &e : pts) must_scan(scanf("%d %d %d", &e[0], &e[1], &e[2]), 3);
  for (auto &e : qs) must_scan(scanf("%d %d %d", &e[0], &e[1], &e[2]), 3);

  Solver sol(n, pts, qs);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  print_all(sol.answer());

  // 出力の整形まで含めたピークを読みたいので、計測値は最後に出す。
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
