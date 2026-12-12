// https://cses.fi/problemset/task/1082 (Sum of Divisors)
//
// 提出は次を実装する。
//   unsigned long long run(unsigned long long n);  // 10^9+7 で割った余り
//
// 1 <= n <= 10^12 で、Σ_{i=1}^{n} σ(i) (σ(i) は i の約数の和) を 10^9+7 で割った余りで返す。
// 例は n = 5 で 21。入力は 1 行に n。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  u64 n;
  must_scan(scanf("%llu", &n), 1);

  auto t0 = chrono::steady_clock::now();
  const u64 ans = run(n);
  auto t1 = chrono::steady_clock::now();

  printf("%llu\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
