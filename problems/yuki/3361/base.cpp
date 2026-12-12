// https://yukicoder.me/problems/no/3361 (２解間格子点)
//
// 提出は次を実装する。
//   unsigned long long run(long long a, long long b, long long c);
//
// A, B, C を受け、A x^2 + B x + C = 0 の 2 実解 α < β の間にある整数の個数
// (α < n < β を満たす整数 n の数) を返す。1 <= |A| <= 10^6、|B|, |C| <= 10^6、
// B^2 - 4AC > 0。例は (1, 1, 0) で 0、(2, 8, 6) で 1、(-1, -2, 1) で 3。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const long long a = (long long)fs.next_int();
  const long long b = (long long)fs.next_int();
  const long long c = (long long)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const u64 ans = run(a, b, c);
  auto t1 = chrono::steady_clock::now();

  printf("%llu\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
