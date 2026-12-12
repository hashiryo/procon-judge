// 【模板】点分树 / 震波 (洛谷 P6329)
//
// n 頂点の木と頂点の値 (1 <= value <= 10^4)、m 個の操作を受ける。0 x k は x から距離 k 以内の値の和、
// 1 x y は頂点 x の値を y にする。x、y、k は直前の問いの答えとの xor で暗号にされている (前の答えが
// 無ければ 0)。0 <= k <= n - 1。復号は提出の側で行い、ハーネスは暗号のままの列を渡す。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<long long> &values, const vector<array<int, 2>> &es);  // 0 始まりの辺
//     vector<long long> run(const vector<array<long long, 3>> &ops);  // ここだけ測る
//   };
//   ops は (種類, a, b)。種類 0 は (a, b) = (x の暗号, k の暗号)、種類 1 は (a, b) = (x の暗号, y の暗号)。
//   run は種類 0 の答えを、操作の順に返す。復号 (前の答えとの xor) は run の中で行う。
//
// 木の静的な作りと初期値の代入は構築子で行い、計測区間には問いの処理だけを置く。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  vector<long long> values(n);
  for (auto &x : values) must_scan(scanf("%lld", &x), 1);
  vector<array<int, 2>> es(n > 0 ? n - 1 : 0);
  for (auto &e : es) {
    must_scan(scanf("%d %d", &e[0], &e[1]), 2);
    --e[0], --e[1];
  }
  vector<array<long long, 3>> ops(m);
  for (auto &e : ops) must_scan(scanf("%lld %lld %lld", &e[0], &e[1], &e[2]), 3);

  Solver sol(n, values, es);
  auto t0 = chrono::steady_clock::now();
  vector<long long> ans = sol.run(ops);
  auto t1 = chrono::steady_clock::now();

  print_all(ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
