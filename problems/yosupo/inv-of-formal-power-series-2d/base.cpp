// https://judge.yosupo.jp/problem/inv_of_formal_power_series_2d
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(const vector<i64> &a, int n, int m);  // 構築。計測区間の外。a は行優先で n*m 個。
//     void run();                                  // 1/f を n*m 項。ここだけ測る。
//     vector<i64> answer() const;                  // 行優先で n*m 個
//   };
//
// 剰余は 998244353 で、入出力は素の整数で渡す。内部表現を提出が選べるようにする
// ためで、理由はハーネスの節に書いてある。変換は O(NM)、計算は O(NM log(NM)) なので、
// 一緒に測ると表現の選び方で乗り方が変わる。構築と取り出しを分けてあるのはそのため。
// a_{0,0} != 0 で渡される。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo-2d.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  vector<i64> a = read_ints(n * m);

  Solver sol(a, n, m);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  // 行ごとに出す。比較はトークン単位なので、空白の入れ方は自由。
  vector<i64> b = sol.answer();
  for (int i = 0; i < n; ++i) {
    vector<i64> row(b.begin() + (size_t)i * m, b.begin() + (size_t)(i + 1) * m);
    print_all(row, ' ');
  }

  // 出力の整形まで含めたピークを読みたいので、計測値は最後に出す。
  report_metrics(
      (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
