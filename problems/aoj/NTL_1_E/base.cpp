// https://onlinejudge.u-aizu.ac.jp/problems/NTL_1_E (Extended Euclid Algorithm)
//
// 提出は次を実装する。
//   pair<long long, long long> run(unsigned long long a, unsigned long long b);
//
// 1 <= a, b <= 10^9。a x + b y = gcd(a, b) の整数解のうち |x| + |y| が最小のものを
// 返す。最小のものが複数あるときは x <= y のもの。ハーネスが「x y」を書く。
// 例は (4, 12) で 1 0、(3, 8) で 3 -1。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const u64 a = (u64)fs.next_int();
  const u64 b = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const auto [x, y] = run(a, b);
  auto t1 = chrono::steady_clock::now();

  char buf[64];
  char *p = put_int(buf, x);
  *p++ = ' ';
  p = put_int(p, y);
  *p++ = '\n';
  fwrite(buf, 1, p - buf, stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
