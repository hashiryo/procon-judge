// https://yukicoder.me/problems/no/2127 (Mod, Sum, Sum, Mod)
//
// 提出は次を実装する。
//   unsigned long long run(unsigned long long n, unsigned long long m);  // 998244353 で割った余り
//
// 1 <= n, m <= 10^9 で、Σ_{i=1}^{n} Σ_{j=1}^{m} (i mod j) を 998244353 で割った余りで返す。
// 例は (2, 3) で 4。入力は 1 行に n と m。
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
