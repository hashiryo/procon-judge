// Joker (BOI 2020 Day 1 Problem 3)。n 頂点 m 辺の単純グラフと、q 個の問いを受ける。
// 問い (l, r) は「辺 l から r まで (両端を含む、1 始まり) を除いた残りに、奇数本の辺からなる閉路があるか」で、
// 答は YES / NO で出す。入力の制約は、1 <= n, m, q <= 2 * 10^5、u != v、同じ 2 頂点の組に辺は高々 1 本、
// 1 <= l <= r <= m。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n);
//     vector<char> run(const vector<pair<int, int>> &edges, const vector<pair<int, int>> &queries);  // ここだけ測る
//   };
//   edges は (u, v) の 0 始まり、queries は (l, r) で、辺 l から r までを除く (0 始まりの閉区間)。
//   run は問いの順に、奇閉路があれば 1、なければ 0 を返す。
// 問いの列は計測区間の中でまとめて渡す。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m, q;
  must_scan(scanf("%d %d %d", &n, &m, &q), 3);
  vector<pair<int, int>> edges(m);
  for (auto &e : edges) {
    must_scan(scanf("%d %d", &e.first, &e.second), 2);
    --e.first, --e.second;
  }
  vector<pair<int, int>> queries(q);
  for (auto &e : queries) {
    must_scan(scanf("%d %d", &e.first, &e.second), 2);
    --e.first, --e.second;
  }

  Solver sol(n);

  auto t0 = chrono::steady_clock::now();
  vector<char> ans = sol.run(edges, queries);
  auto t1 = chrono::steady_clock::now();

  string out;
  out.reserve(ans.size() * 4);
  for (char a : ans) out += a ? "YES\n" : "NO\n";
  fputs(out.c_str(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
