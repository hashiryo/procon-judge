// https://atcoder.jp/contests/abc469/tasks/abc469_g
//
// 'a' と 'b' からなる K 本の文字列 S_1..S_K がある。i > K では S_i = S_{i-1} + S_{i-2} + ... + S_{i-K} (この順の連結) とする。
// 英小文字の列 T に、S_N の文字を先頭から順に操作として当てる。'a' は T の先頭の文字を末尾へ移し、'b' は T 全体を反転する。
// 当て終えた T を答える。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(const vector<string> &s, long long n, const string &t);  // s は S_1..S_K。計測区間の外。
//     void run();                                                    // ここだけ測る。
//     const string &answer() const;                                  // 当て終えた T。
//   };
// テストデータは自作 (gen.py)。AtCoder はテストケースを公開していない。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int k;
  must_scan(scanf("%d", &k), 1);
  vector<string> s(k);
  for (auto &w : s) w = read_token();
  long long n;
  must_scan(scanf("%lld", &n), 1);
  const string t = read_token();

  Solver sol(s, n, t);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  const string out = sol.answer() + '\n';
  fwrite(out.data(), 1, out.size(), stdout);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
