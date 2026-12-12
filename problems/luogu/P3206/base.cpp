// [HNOI2010] 城市建设 (洛谷 P3206)
//
// n 個の都市と、m 本の道の候補、q 個の通知を受ける。道 i は都市 x_i と y_i を結び、建設費は z_i で、
// 通知 k d で道 k の建設費が d に変わる。通知のたびに、すべての都市を結ぶのに要る建設費の和の最小を出す。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<array<long long, 3>> &es);  // (u, v, w)。0 始まり
//     vector<long long> run(const vector<array<long long, 2>> &ops);  // (k, d)。k は 0 始まり
//   };
//   run は、通知のたびに道 k の重みを d に替えてから答えを出し、その列を返す。
//   重みの変更は、提出の側で「古い版の辺を消して新しい版の辺を足す」に直してから解く。
// 頂点は 0 始まりに直してから渡す。全部の都市がつながることは、テストデータで保証している。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m, q;
  must_scan(scanf("%d %d %d", &n, &m, &q), 3);
  vector<array<long long, 3>> es(m);
  for (auto &e : es) {
    must_scan(scanf("%lld %lld %lld", &e[0], &e[1], &e[2]), 3);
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
