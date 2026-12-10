// https://loj.ac/p/6235 (「区间素数个数」)
//
// 提出は次を実装する。
//   unsigned long long run(unsigned long long n);
//
// 1 以上 n 以下の素数の個数 π(n) を返す。2 <= n <= 10^11 で、答えは 64 bit に収まる
// (π(10^11) = 4118054813)。公式のケースは 40 ファイルで、すべて n が 1 つだけの入力。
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
