// https://yukicoder.me/problems/no/3493 (等比数列の和の素因数)
//
// 提出は次を実装する。
//   bool run(unsigned long long n, unsigned long long p);
//
// N (0 <= N <= 10^18) と素数 P (2 <= P <= 10^18) を受け、Σ_{i=0}^N n^i が P で
// 割り切れる正整数 n があるかを返す。ハーネスが true を Yes、false を No と書く。
// 例は (0, 2) で No、(1, 3) で Yes、(2, 7) で Yes。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const u64 n = (u64)fs.next_int();
  const u64 p = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const bool ans = run(n, p);
  auto t1 = chrono::steady_clock::now();

  fputs(ans ? "Yes\n" : "No\n", stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
