// https://codeforces.com/problemset/problem/1009/F
//
// 頂点 1 が根の木が n 頂点と n - 1 本の辺で与えられる。各頂点 v について、v の部分木で v からの距離が d の
// 頂点の数が最大になる最小の d を答える (dominant index)。1 ≤ n ≤ 10^6。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<array<int, 2>> &es);  // 0 始まりの辺の列 (無向)。木の根は 0
//     vector<int> run();                               // 頂点 0 から順に、各頂点の dominant index (深さ)
//   };
//
// 構築子と run を合わせて測る。木を作るところが実装ごとに違うので、どちらも計測区間の中に置く。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n;
  must_scan(scanf("%d", &n), 1);
  vector<array<int, 2>> es(n > 0 ? n - 1 : 0);
  for (auto &e : es) {
    must_scan(scanf("%d %d", &e[0], &e[1]), 2);
    --e[0], --e[1];
  }

  auto t0 = chrono::steady_clock::now();
  Solver sol(n, es);
  const vector<int> ans = sol.run();
  auto t1 = chrono::steady_clock::now();

  print_all(ans);
  report_metrics(
      (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
