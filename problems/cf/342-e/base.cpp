// Xenia and Tree (Codeforces 342E)
//
// n 頂点の木 (1 始まり) と m 個の操作。t = 1 は青い頂点 v を赤く塗る。t = 2 は v から一番近い赤い頂点までの
// 距離を出す。最初は頂点 1 だけが赤い。2 <= n <= 10^5、1 <= m <= 10^5。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<array<int, 2>> &es);  // 0 始まりの辺。頂点 0 は最初から赤い
//     vector<int> run(const vector<array<int, 2>> &ops);  // ここだけ測る
//   };
//   ops は (種類, v) で、v は 0 始まり。種類は 0 = 赤く塗る、1 = 一番近い赤い頂点までの距離。
//   run は種類 1 の答えを、操作の順に返す。
//
// 木の静的な作りは構築子で行い、計測区間には問いの処理だけを置く。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  vector<array<int, 2>> es(n > 0 ? n - 1 : 0);
  for (auto &e : es) {
    must_scan(scanf("%d %d", &e[0], &e[1]), 2);
    --e[0], --e[1];
  }
  vector<array<int, 2>> ops(m);
  for (auto &e : ops) {
    must_scan(scanf("%d %d", &e[0], &e[1]), 2);
    --e[0], --e[1];
  }

  Solver sol(n, es);
  auto t0 = chrono::steady_clock::now();
  vector<int> ans = sol.run(ops);
  auto t1 = chrono::steady_clock::now();

  print_all(ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
