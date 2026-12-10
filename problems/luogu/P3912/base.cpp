// https://hydro.ac/p/luogu-P3912 (洛谷 P3912 "素数个数")
//
// 提出は次を実装する。
//   unsigned long long run(unsigned long long n);
//
// 1 以上 n 以下の素数の個数 π(n) を返す。1 <= n <= 10^8 で、答えは 64 bit に収まる
// (π(10^8) = 5761455)。例は n = 10 で 4。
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
