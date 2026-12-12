// https://cses.fi/problemset/task/1713 (Counting Divisors)
//
// 提出は次を実装する。
//   std::vector<unsigned> run(const std::vector<unsigned>& xs);
//
// n 個の正整数を受け、それぞれの約数の個数を順に返す。1 <= n <= 10^5、1 <= x_i <= 10^6。
// 例は 16, 17, 18 で 5, 2, 6。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int n = fs.next_i32();
  vector<unsigned> xs(n);
  for (auto &x : xs) x = (unsigned)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const vector<unsigned> r = run(xs);
  auto t1 = chrono::steady_clock::now();

  print_all(r);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
