// https://hydro.ac/p/luogu-P1932 (洛谷 P1932「A+B A-B A*B A/B A%B Problem」)
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(const std::string &a, const std::string &b);  // 10 進の文字列。構築。計測区間の外。
//     void run();                                          // 5 つの計算。ここだけ測る。
//     std::vector<std::string> answers() const;            // 和、差、積、商、余り。整形は計測区間の外。
//   };
//
// 2 行に 1 つずつ、0 < A, B <= 10^10000 の正整数が 10 進で書かれている (桁数が 10^4 まで)。
// 和、差、積、商、余りを順に 1 行ずつ出す。テストデータが更新されて、差が負になる組もある。
// 商と余りは C++ の切り捨ての除法に合わせる (A, B > 0 なのでどちらも 0 以上)。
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

  const vector<string> ans = sol.answers();
  string out;
  for (const auto &s : ans) {
    out += s;
    out += '\n';
  }
  fwrite(out.data(), 1, out.size(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
