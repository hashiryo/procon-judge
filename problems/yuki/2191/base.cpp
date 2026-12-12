// https://yukicoder.me/problems/no/2191 (一元二次式 mod 奇素数)
//
// 提出は次を実装する。
//   bool run(unsigned long long p);
//
// 奇素数 P (P < 10^9) を受け、K = (P - 1) / 2 として
// n^2 + 3n + K^2 + 4K + 2 ≡ 0 (mod P) に整数解 n があるかを返す。
// ハーネスが true を YES、false を NO と書く。例は 3 で NO、5 で NO、7 で YES。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const u64 p = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const bool ans = run(p);
  auto t1 = chrono::steady_clock::now();

  fputs(ans ? "YES\n" : "NO\n", stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
