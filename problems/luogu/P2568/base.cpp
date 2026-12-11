// https://hydro.ac/p/luogu-P2568 (洛谷 P2568 "GCD"、bzoj2818 の写し)
//
// 提出は次を実装する。
//   unsigned long long run(unsigned long long n);
//
// 1 <= x, y <= n で gcd(x, y) が素数になる組の個数を返す。1 <= n <= 10^7。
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
