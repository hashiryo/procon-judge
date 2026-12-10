// https://hydro.ac/p/luogu-P1403 (洛谷 P1403 [AHOI2005] 约数研究)
//
// 提出は次を実装する。
//   unsigned long long run(unsigned long long n);
//
// n 以下の約数関数の和 D(n) = Σ_{i=1}^{n} f(i) = Σ_{i=1}^{n} ⌊n/i⌋ を返す。1 <= n <= 10^6。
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
