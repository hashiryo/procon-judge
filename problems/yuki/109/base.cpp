// https://yukicoder.me/problems/no/109 (N! mod M)
//
// 提出は次を実装する。
//   vector<unsigned long long> run(const vector<array<unsigned long long, 2>>& qs);
//
// T 件 (1 <= T <= 100) の (N, M) を受け、N! mod M を順に返す。1 <= M <= 10^9 で
// M は合成数でもよく、max(0, M - 10^5) <= N <= 10^9。
// 例は (0, 2) で 1、(5, 100) で 20、(1000000000, 1) で 0。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int t = fs.next_i32();
  vector<array<u64, 2>> qs(t);
  for (auto &e : qs) e[0] = (u64)fs.next_int(), e[1] = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const vector<u64> r = run(qs);
  auto t1 = chrono::steady_clock::now();

  print_all(r);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
