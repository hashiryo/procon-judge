// https://judge.yosupo.jp/problem/polynomial_interpolation_on_geometric_sequence
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(const vector<i64> &y, i64 a, i64 r);  // 構築。計測区間の外。
//     void run();                                 // f(ar^i) = y_i の f を N 項。ここだけ測る。
//     vector<i64> answer() const;                 // 係数 N 個
//   };
//
// 剰余は 998244353 で、入出力は素の整数で渡す。内部表現を提出が選べるようにする
// ためで、理由はハーネスの節に書いてある。変換は O(N)、計算は O(M(N)) なので、
// 一緒に測ると表現の選び方で乗り方が変わる。構築と取り出しを分けてあるのはそのため。
// N = 0 のときは y が空で、答えも空になる。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo-chirp.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n;
  i64 a, r;
  must_scan(scanf("%d %lld %lld", &n, &a, &r), 3);
  vector<i64> y = read_ints(n);

  Solver sol(y, a, r);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  print_all(sol.answer(), ' ');

  // 出力の整形まで含めたピークを読みたいので、計測値は最後に出す。
  report_metrics(
      (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
