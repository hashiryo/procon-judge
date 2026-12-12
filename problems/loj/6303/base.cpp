// https://loj.ac/p/6303 (「水题」)
//
// 提出は次を実装する。
//   vector<unsigned long long> run(const vector<array<unsigned long long, 2>>& qs);
//
// 入力は個数を持たず、1 行に 1 組の n, k が入力の終わりまで並ぶ (組数 <= 200、
// 1 <= n <= 5×10^18、1 < k <= 10^13)。k^x が n! を割り切る最大の非負整数 x を返す。
// 例は (10, 3) で 4 (3^4 = 81 は 10! = 3628800 を割り切り、3^5 = 243 は割り切らない)。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  vector<array<u64, 2>> qs;
  for (u64 n, k; scanf("%llu %llu", &n, &k) == 2;) qs.push_back({n, k});

  auto t0 = chrono::steady_clock::now();
  const vector<u64> r = run(qs);
  auto t1 = chrono::steady_clock::now();

  print_all(r);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
