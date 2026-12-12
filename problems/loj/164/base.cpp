// https://loj.ac/p/164 (「高精度除法」)
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(const std::string &a, const std::string &b);  // 10 進の文字列。構築。計測区間の外。
//     void run();                                          // 商 a / b を求める。ここだけ測る。
//     std::string answer() const;                          // 商の 10 進。整形は計測区間の外。
//   };
//
// 2 行に 1 つずつ、1 <= b <= a < 10^100000 の正整数が 10 進で書かれている。floor(a / b) を 1 行で出す。
// 内部表現は提出が選べるようにし、文字列との変換は計測区間の外に置く。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  const string sa = read_token();
  const string sb = read_token();

  Solver sol(sa, sb);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  const string ans = sol.answer();
  fwrite(ans.data(), 1, ans.size(), stdout);
  putchar('\n');
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
