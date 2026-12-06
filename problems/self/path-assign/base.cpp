// 木 (n 頂点、0 始まりの辺の列) と、各頂点の初期値が与えられる。次の操作を q 回、この順に行う。
//   u v x : パス u-v の上のすべての頂点の値を x にする (u = v なら 1 頂点)。
// すべての操作のあとの、各頂点の値を 0 始まりの頂点の順に答える。1 <= n, q <= 2 * 10^5、
// 0 <= 初期値, x <= 10^9。代入には逆元が無いので、パスの和を引き算する解き方は使えない。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<array<int, 2>> &es, const vector<int> &init);
//     void assign_path(int u, int v, int x);  // q 回、この順に呼ぶ
//     vector<int> answer();                   // すべての操作のあとの各頂点の値
//   };
//
// 構築子と、すべての assign_path と answer を合わせて測る。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, q;
  must_scan(scanf("%d %d", &n, &q), 2);
  vector<array<int, 2>> es(n > 0 ? n - 1 : 0);
  for (auto &e : es) {
    must_scan(scanf("%d %d", &e[0], &e[1]), 2);
    --e[0], --e[1];
  }
  vector<int> init(n);
  for (auto &x : init) must_scan(scanf("%d", &x), 1);
  vector<array<int, 3>> ops(q);
  for (auto &e : ops) {
    must_scan(scanf("%d %d %d", &e[0], &e[1], &e[2]), 3);
    --e[0], --e[1];
  }

  auto t0 = chrono::steady_clock::now();
  Solver sol(n, es, init);
  for (const auto &e : ops) sol.assign_path(e[0], e[1], e[2]);
  const vector<int> ans = sol.answer();
  auto t1 = chrono::steady_clock::now();

  print_all(ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
