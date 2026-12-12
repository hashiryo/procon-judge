// https://yukicoder.me/problems/no/3179 (3 time mod)
//
// 提出は次を実装する。
//   unsigned long long run(unsigned long long n,
//                          unsigned long long p, unsigned long long q, unsigned long long r,
//                          unsigned long long a, unsigned long long b, unsigned long long c);
//
// N (0 <= N <= 10^18)、P, Q, R (1 <= P,Q,R <= 10^6、どの 2 つも互いに素)、
// A < P、B < Q、C < R を受け、0 <= x <= N で x ≡ A (mod P)、x ≡ B (mod Q)、
// x ≡ C (mod R) を満たす x の個数を返す。互いに素なので中国剰余定理の解は
// P Q R を法として 1 つに決まり、その最小の非負解を x0 とすると、答えは
// x0 <= N のとき floor((N - x0) / (P Q R)) + 1、そうでなければ 0 になる。
// 例は (71, 2, 3, 5, 0, 1, 2) で 2。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const unsigned long long n = (unsigned long long)fs.next_int();
  const unsigned long long p = (unsigned long long)fs.next_int();
  const unsigned long long q = (unsigned long long)fs.next_int();
  const unsigned long long r = (unsigned long long)fs.next_int();
  const unsigned long long a = (unsigned long long)fs.next_int();
  const unsigned long long b = (unsigned long long)fs.next_int();
  const unsigned long long c = (unsigned long long)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const unsigned long long ans = run(n, p, q, r, a, b, c);
  auto t1 = chrono::steady_clock::now();

  printf("%llu\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
