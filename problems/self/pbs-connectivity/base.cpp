// 辺を足して連結になる最初の時刻。n 頂点の無向グラフに、辺を 1 本ずつ m 回足す。問い (u, v) ごとに、
// u と v が連結になるまでに足した辺の数を答える。最初から連結 (u = v など) なら 0、m 本足しても
// 連結でなければ -1。並列二分探索 (全体二分) の典型。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<pair<int, int>> &edges, const vector<pair<int, int>> &qs);
//     void run();                         // ここだけ測る
//     const vector<int> &answer() const;  // 問いの順に q 個
//   };
//
// 1 <= n <= 2 * 10^5、0 <= m, q <= 2 * 10^5。辺は自己ループと重複を含んでよい。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m, q;
  must_scan(scanf("%d %d %d", &n, &m, &q), 3);
  vector<pair<int, int>> edges(m), qs(q);
  for (auto &e : edges) must_scan(scanf("%d %d", &e.first, &e.second), 2);
  for (auto &e : qs) must_scan(scanf("%d %d", &e.first, &e.second), 2);

  Solver sol(n, edges, qs);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  print_all(sol.answer());

  // 出力の整形まで含めたピークを読みたいので、計測値は最後に出す。
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
