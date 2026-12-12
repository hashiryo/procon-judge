// https://atcoder.jp/contests/abc156/tasks/abc156_d (ABC 156 D「Bouquet」)
//
// 提出は次を実装する。
//   long long run(long long n, long long a, long long b);
//
// n (2 <= n <= 10^9)、a、b (1 <= a < b <= min(n, 2*10^5)) を読み、1 本以上で本数が a でも
// b でもない花束の種類数 2^n - 1 - C(n, a) - C(n, b) を 10^9+7 で割った余りを返す。
// テストデータは自作 (AtCoder は公開していない) の 14 ケース。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const long long n = fs.next_int();
  const long long a = fs.next_int();
  const long long b = fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const long long ans = run(n, a, b);
  auto t1 = chrono::steady_clock::now();

  printf("%lld\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
