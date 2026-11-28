// https://judge.yosupo.jp/problem/conversion_from_monomial_basis_to_newton_basis
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(const vector<i64> &a, const vector<i64> &p);  // 構築。計測区間の外。
//     void run();                                         // Newton 基底の係数。ここだけ測る。
//     vector<i64> answer() const;                         // 係数 N 個
//   };
//
// 剰余は 998244353 で、入出力は素の整数で渡す。内部表現を提出が選べるようにする
// ためで、理由はハーネスの節に書いてある。変換は O(N)、計算は O(M(N) log N) なので、
// 一緒に測ると表現の選び方で乗り方が変わる。構築と取り出しを分けてあるのはそのため。
// N = 0 のときは a と p が空で、答えも空になる。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo-newton.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n;
  must_scan(scanf("%d", &n), 1);
  vector<i64> a = read_ints(n), p = read_ints(n);

  Solver sol(a, p);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  print_all(sol.answer(), ' ');

  // 出力の整形まで含めたピークを読みたいので、計測値は最後に出す。
  report_metrics(
      (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
