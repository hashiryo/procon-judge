// https://cses.fi/problemset/task/2417 (Counting Coprime Pairs)
//
// 提出は次を実装する。
//   unsigned long long run(const std::vector<unsigned int>& a);
//
// n 個の正整数を受け、互いに素な (i, j) (1 <= i < j <= n) の個数を返す。
// 1 <= n <= 10^5、1 <= a_i <= 10^6。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int n = fs.next_i32();
  vector<unsigned> a(n);
  for (auto &x : a) x = (unsigned)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const u64 ans = run(a);
  auto t1 = chrono::steady_clock::now();

  printf("%llu\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
