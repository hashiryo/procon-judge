// https://atcoder.jp/contests/abc114/tasks/abc114_d (ABC 114 D「756」)
//
// 提出は次を実装する。
//   long long run(int n);
//
// 整数 N を読み、N! の約数のうち、約数をちょうど 75 個持つもの (七五数) の個数を返す。
// 1 <= N <= 100。テストデータは自作 (AtCoder は公開していない) の 14 ケース。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int n = fs.next_i32();

  auto t0 = chrono::steady_clock::now();
  const long long ans = run(n);
  auto t1 = chrono::steady_clock::now();

  printf("%lld\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
