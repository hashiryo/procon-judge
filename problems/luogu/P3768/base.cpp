// https://hydro.ac/p/luogu-P3768 (洛谷 P3768「简单的数学题」)
//
// 提出は次を実装する。
//   unsigned long long run(unsigned long long p, unsigned long long n);
//
// Σ_{i=1}^{n} Σ_{j=1}^{n} i j gcd(i,j) を p で割った余りを返す。
// 5×10^8 <= p <= 1.1×10^9 の素数で、1 <= n <= 10^10。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const u64 p = (u64)fs.next_int(), n = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const u64 ans = run(p, n);
  auto t1 = chrono::steady_clock::now();

  printf("%llu\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
