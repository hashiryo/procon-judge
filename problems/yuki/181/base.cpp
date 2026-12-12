// https://yukicoder.me/problems/no/181 (A↑↑N mod M)
//
// 提出は次を実装する。
//   unsigned long long run(unsigned long long a, unsigned long long n, unsigned long long m);
//
// A (1 <= A <= 10^9)、N (0 <= N <= 10^9)、M (1 <= M <= 2000) を受け、A↑↑N を M で
// 割った余りを返す。A↑↑0 = 1、A↑↑N = A^(A↑↑(N-1)) (N >= 1)。
// 例は (3, 2, 100) で 27、(3, 3, 100) で 87、(87654321, 0, 1234) で 1。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const u64 a = (u64)fs.next_int();
  const u64 n = (u64)fs.next_int();
  const u64 m = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const u64 ans = run(a, n, m);
  auto t1 = chrono::steady_clock::now();

  printf("%llu\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
