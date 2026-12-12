// [ZJOI2007] 捉迷藏 (洛谷 P2056)
//
// n 頂点の木 (1 <= n <= 10^5、1 始まり) と Q 個 (1 <= Q <= 5 * 10^5) の操作を受ける。最初はどの部屋の明かりも
// 消えている。C i は部屋 i の明かりを切り替え (消えていれば点け、点いていれば消す)、G は明かりの消えている
// 2 部屋の距離の最大を問う。消えている部屋が 1 つだけなら 0、無ければ -1 を答える。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<array<int, 2>> &es);  // 0 始まりの辺 (u, v)
//     vector<long long> run(const vector<array<int, 2>> &ops);  // ここだけ測る
//   };
//   ops は (種類, v)。種類 0 は C で、頂点 v (0 始まり) の明かりを切り替える。種類 1 は G で、v は使わない。
//   run は各 G の答えを操作の順に返す。
//
// 木の静的な作りと、最初に全部の部屋の明かりを消えている状態にすることは構築子で行い、
// 計測区間には操作の処理だけを置く。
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
  int q;
  must_scan(scanf("%d", &q), 1);
  vector<array<int, 2>> ops(q);
  for (auto &e : ops) {
    char c;
    must_scan(scanf(" %c", &c), 1);
    if (c == 'C') {
      must_scan(scanf("%d", &e[1]), 1);
      --e[1], e[0] = 0;
    } else {
      e[0] = 1, e[1] = 0;
    }
  }

  Solver sol(n, es);
  auto t0 = chrono::steady_clock::now();
  vector<long long> ans = sol.run(ops);
  auto t1 = chrono::steady_clock::now();

  print_all(ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
