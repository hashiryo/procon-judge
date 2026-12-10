// https://onlinejudge.u-aizu.ac.jp/problems/GRL_3_A
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<array<int, 2>> &edges);  // 無向辺の列 (0 始まり)。edges を覚えるだけにする。
//                                                         // edges は Solver より長く生きる
//     void run();                                         // block-cut 木と隣接を組む。ここだけ測る。
//     vector<int> answer() const;                         // 関節点を昇順に (木で次数が 1 より大きい元の頂点)
//   };
//
// 隣接の組み立てと作業領域の確保も run() の中に置く (yosupo-biconnected-components と同じ)。
// answer() は計測区間の外で呼ぶ。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  vector<array<int, 2>> edges(m);
  for (auto &e : edges) must_scan(scanf("%d %d", &e[0], &e[1]), 2);

  Solver s(n, edges);

  auto t0 = chrono::steady_clock::now();
  s.run();
  auto t1 = chrono::steady_clock::now();

  print_all(s.answer());

  // 出力の整形まで含めたピークを読みたいので、計測値は最後に出す。
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
