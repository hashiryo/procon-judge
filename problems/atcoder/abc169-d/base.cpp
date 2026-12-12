// https://atcoder.jp/contests/abc169/tasks/abc169_d (ABC 169 D「Div Game」)
//
// 提出は次を実装する。
//   long long run(unsigned long long n);
//
// 正の整数 N (1 <= N <= 10^12) を読み、N から素数の冪 p^e (同じ p^e は 1 回まで) を
// 選んで割っていく操作の最大回数を返す。
// テストデータは自作 (AtCoder は公開していない) の 16 ケース。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const unsigned long long n = (unsigned long long)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const long long ans = run(n);
  auto t1 = chrono::steady_clock::now();

  printf("%lld\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
