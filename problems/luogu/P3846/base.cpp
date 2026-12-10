// https://hydro.ac/p/luogu-P3846 (洛谷 P3846 "【模板】BSGS / [TJOI2007] 可爱的质数")
//
// 提出は次を実装する。
//   long long run(unsigned long long p, unsigned long long b, unsigned long long n);
//
// p は素数で 2 <= b < p < 2^31、1 <= n < p。b^l ≡ n (mod p) となる最小の非負の l を返し、
// 解が無ければ -1 を返す。ハーネスが -1 を "no solution" に直して書く。例は 5 2 3 で 3。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  u64 p, b, n;
  must_scan(scanf("%llu %llu %llu", &p, &b, &n), 3);

  auto t0 = chrono::steady_clock::now();
  const long long ans = run(p, b, n);
  auto t1 = chrono::steady_clock::now();

  if (ans < 0) puts("no solution");
  else printf("%lld\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
