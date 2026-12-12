// [ZJOI2015] 幻想乡战略游戏 (洛谷 P3345)
//
// n 頂点の重みつきの木 (1 <= n <= 10^5、1 始まり、辺の重み 1 <= c <= 10^3) と Q 個 (1 <= Q <= 10^5) の操作を
// 受ける。各操作 u e は頂点 u の兵力を e だけ増やす (0 <= |e| <= 10^3、負なら減らす)。兵力はどの時点でも
// 0 以上。操作のたびに、供給所を 1 つの頂点に置いたときの Σ d_v dist(u, v) の最小を答える。
// 初期の兵力はすべて 0。どの頂点の次数も 20 以下。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<array<int, 3>> &es);  // 0 始まりの辺 (u, v, w)
//     vector<long long> run(const vector<array<long long, 2>> &ops);  // ここだけ測る
//   };
//   ops は (u, e)。u は 0 始まりで、頂点 u の兵力を e だけ増やす。run は各操作のあとの最小の費用を、
//   操作の順に返す。
//
// 木の静的な作りは構築子で行い、計測区間には操作の処理だけを置く。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, q;
  must_scan(scanf("%d %d", &n, &q), 2);
  vector<array<int, 3>> es(n > 0 ? n - 1 : 0);
  for (auto &e : es) {
    must_scan(scanf("%d %d %d", &e[0], &e[1], &e[2]), 3);
    --e[0], --e[1];
  }
  vector<array<long long, 2>> ops(q);
  for (auto &e : ops) {
    must_scan(scanf("%lld %lld", &e[0], &e[1]), 2);
    --e[0];
  }

  Solver sol(n, es);
  auto t0 = chrono::steady_clock::now();
  vector<long long> ans = sol.run(ops);
  auto t1 = chrono::steady_clock::now();

  print_all(ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
