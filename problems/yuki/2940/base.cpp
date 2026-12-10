// https://yukicoder.me/problems/no/2940 (Sigma Sigma Div Floor Problem)
//
// 提出は次を実装する。
//   unsigned long long run(unsigned long long n);
//
// Σ_{i=1}^{n} Σ_{j=1}^{i} ⌊i/j⌋ を 998244353 で割った余りを返す。
// 1 <= n <= 1.2*10^6 で、AC 判定とは別に 1 <= n <= 10^15 の evil ケースがある。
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
