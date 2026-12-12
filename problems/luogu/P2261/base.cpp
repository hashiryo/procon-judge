// https://hydro.ac/p/luogu-P2261 (P2261 "[CQOI2007] 余数求和")
//
// 提出は次を実装する。
//   unsigned long long run(unsigned long long n, unsigned long long k);
//
// 1 <= n, k <= 10^9 で、Σ_{i=1}^{n} (k mod i) を返す。例は (10, 5) で 29。
// 入力は 1 行に n と k。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  u64 n, k;
  must_scan(scanf("%llu %llu", &n, &k), 2);

  auto t0 = chrono::steady_clock::now();
  const u64 ans = run(n, k);
  auto t1 = chrono::steady_clock::now();

  printf("%llu\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
