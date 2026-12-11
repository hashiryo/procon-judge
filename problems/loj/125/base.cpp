// https://loj.ac/p/125 (「除数函数求和 2」)
//
// 提出は次を実装する。
//   unsigned long long run(unsigned long long n);
//
// Σ_{i=1}^{n} (2 σ_2(i) + 3 σ_1(i) + 5 σ_0(i)) を 998244353 で割った余りを返す。
// σ_k(i) = Σ_{d|i} d^k。1 <= n <= 10^9。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const u64 n = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const u64 ans = run(n);
  auto t1 = chrono::steady_clock::now();

  printf("%llu\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
