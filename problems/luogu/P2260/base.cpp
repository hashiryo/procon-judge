// https://hydro.ac/p/luogu-P2260 (P2260 "[清华集训 2012] 模积和")
//
// 提出は次を実装する。
//   unsigned long long run(unsigned long long n, unsigned long long m);
//
// 1 <= n, m <= 10^9 で、Σ_{i=1}^{n} Σ_{j=1}^{m} (n mod i)(m mod j) (i != j) を 19940417 で
// 割った余りで返す。例は (3, 4) で 1、(123456, 654321) で 116430。入力は 1 行に n と m。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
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
