// https://atcoder.jp/contests/abc209/tasks/abc209_e
//
// 高橋辞書に N 個の単語 s_1..s_N がある。2 人は高橋君から始めて交互に単語を言う。前の人が言った単語の最後の 3 文字で
// 始まる単語を言わなければならず、言えなくなった方が負ける。同じ単語は何度でも使える。
// 各 i について、高橋君が s_i から始めたときの勝敗 (Takahashi / Aoki / Draw) を出力する。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(const vector<string> &s);  // 計測区間の外。
//     void run();                       // ここだけ測る。
//     vector<int> answer() const;       // 各単語: 1 = Takahashi, -1 = Aoki, 0 = Draw
//   };
// テストデータは自作 (gen.py)。AtCoder はテストケースを公開していない。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n;
  must_scan(scanf("%d", &n), 1);
  vector<string> s(n);
  for (auto &w : s) w = read_token();

  Solver sol(s);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  const vector<int> ans = sol.answer();
  string out;
  out.reserve(size_t(n) * 10);
  for (int i = 0; i < n; ++i) {
    if (ans[i] > 0) out += "Takahashi\n";
    else if (ans[i] < 0) out += "Aoki\n";
    else out += "Draw\n";
  }
  fwrite(out.data(), 1, out.size(), stdout);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
