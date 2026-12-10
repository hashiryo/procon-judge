// https://hydro.ac/p/luogu-P3935 (洛谷 P3935 "Calculating")
//
// 提出は次を実装する。
//   unsigned long long run(unsigned long long l, unsigned long long r);  // 998244353 で割った余り
//
// Σ_{i=l}^{r} d(i) を 998244353 で割った余りを返す。1 <= l <= r <= 1.6×10^14。
// D(x) = Σ_{i<=x} d(i) として D(r) - D(l-1) を出す。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  u64 l, r;
  must_scan(scanf("%llu %llu", &l, &r), 2);

  auto t0 = chrono::steady_clock::now();
  const u64 ans = run(l, r);
  auto t1 = chrono::steady_clock::now();

  printf("%llu\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
