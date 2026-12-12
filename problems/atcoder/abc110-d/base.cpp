// https://atcoder.jp/contests/abc110/tasks/abc110_d (ABC 110 D「Factorization」)
//
// 提出は次を実装する。
//   long long run(int n, long long m);
//
// 正整数 N, M を読み、a_1 * a_2 * ... * a_N = M となる長さ N の正整数列 a の個数を
// 10^9+7 で割った余りを返す。1 <= N <= 10^5、1 <= M <= 10^9。
// テストデータは自作 (AtCoder は公開していない) の 16 ケース。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int n = fs.next_i32();
  const long long m = fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const long long ans = run(n, m);
  auto t1 = chrono::steady_clock::now();

  printf("%lld\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
