// https://cses.fi/problemset/task/2182 (Divisor Analysis)
//
// 提出は次を実装する。
//   std::array<unsigned long long, 3> run(const std::vector<unsigned long long>& xs,
//                                         const std::vector<unsigned long long>& ks);
//
// 素因数分解 N = x_1^{k_1} ... x_n^{k_n} (x_i は素数) を受け、N の約数の個数・総和・総積を
// 10^9+7 で割った余りを、この順で返す。1 <= n <= 10^5、2 <= x_i <= 10^6、1 <= k_i <= 10^9。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int n = fs.next_i32();
  vector<u64> xs(n), ks(n);
  for (int i = 0; i < n; ++i) xs[i] = (u64)fs.next_int(), ks[i] = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const auto r = run(xs, ks);
  auto t1 = chrono::steady_clock::now();

  printf("%llu %llu %llu\n", r[0], r[1], r[2]);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
