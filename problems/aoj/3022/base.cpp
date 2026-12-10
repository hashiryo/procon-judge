// https://onlinejudge.u-aizu.ac.jp/problems/3022
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<long long> &w, const vector<array<int, 2>> &edges);
//     // w は頂点ごとの重み (長さ n)、edges は 0 始まりの無向辺の列。どちらも Solver より長く生きる。
//     void run();                        // block-cut 木と隣接を組み、部分木の重みの和を取る。ここだけ測る。
//     vector<long long> answer() const;  // 各頂点 v を消したときの、残る成分の重みの最大 (長さ n、v の順)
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
  vector<long long> w(n);
  for (auto &x : w) must_scan(scanf("%lld", &x), 1);
  vector<array<int, 2>> edges(m);
  for (auto &e : edges) {
    must_scan(scanf("%d %d", &e[0], &e[1]), 2);
    --e[0], --e[1];
  }

  Solver s(n, w, edges);

  auto t0 = chrono::steady_clock::now();
  s.run();
  auto t1 = chrono::steady_clock::now();

  print_all(s.answer());

  // 出力の整形まで含めたピークを読みたいので、計測値は最後に出す。
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
