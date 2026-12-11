// https://yukicoder.me/problems/no/3688 (LCM Sum)
//
// 提出は次を実装する。
//   unsigned long long run(unsigned long long n, unsigned long long m);  // 998244353 で割った余り
//
// 1 <= a <= N、1 <= b <= M のすべての組の lcm(a, b) の総和を 998244353 で割った余りで返す。
// 1 <= N, M <= 3×10^7。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  u64 n, m;
  must_scan(scanf("%llu %llu", &n, &m), 2);

  auto t0 = chrono::steady_clock::now();
  const u64 ans = run(n, m);
  auto t1 = chrono::steady_clock::now();

  printf("%llu\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
