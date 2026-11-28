// https://judge.yosupo.jp/problem/multipoint_evaluation_on_geometric_sequence
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(const vector<i64> &c, i64 a, i64 r, int m);  // 構築。計測区間の外。
//     void run();                                         // f(ar^i) を M 個。ここだけ測る。
//     vector<i64> answer() const;                         // M 個の値
//   };
//
// 剰余は 998244353 で、入出力は素の整数で渡す。内部表現を提出が選べるようにする
// ためで、理由はハーネスの節に書いてある。変換は O(N)、計算は O(M(N + M)) なので、
// 一緒に測ると表現の選び方で乗り方が変わる。構築と取り出しを分けてあるのはそのため。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo-chirp.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m;
  i64 a, r;
  must_scan(scanf("%d %d %lld %lld", &n, &m, &a, &r), 4);
  vector<i64> c = read_ints(n);

  Solver sol(c, a, r, m);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  print_all(sol.answer(), '\n');

  // 出力の整形まで含めたピークを読みたいので、計測値は最後に出す。
  report_metrics(
      (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
