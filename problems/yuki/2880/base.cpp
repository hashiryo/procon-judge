// https://yukicoder.me/problems/no/2880 (Max Sigma Mod)
//
// 提出は次を実装する。
//   unsigned long long run(unsigned long long n, unsigned long long m);
//
// 1 <= n, m <= 2×10^5 で、max_{1 <= x <= n} Σ_{i=1}^{m} (x mod i) を返す。
// 例は (3, 2) で 1、(173, 972) で 143552。入力は 1 行に n と m。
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
