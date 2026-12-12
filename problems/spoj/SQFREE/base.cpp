// https://hydro.ac/p/spoj-SQFREE (SPOJ SQFREE "Square-free integers")
//
// 提出は次を実装する。
//   vector<unsigned long long> run(const vector<unsigned long long>& ns);
//
// T 個の n (T <= 100、1 <= n <= 10^14) を受け、n 以下の無平方数の個数を順に返す。
// 例は (1, 1000, 10^14) で (1, 608, 60792710185947)。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int t = fs.next_i32();
  vector<u64> ns(t);
  for (auto &x : ns) x = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const vector<u64> r = run(ns);
  auto t1 = chrono::steady_clock::now();

  print_all(r);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
