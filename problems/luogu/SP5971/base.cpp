// https://hydro.ac/p/spoj-LCMSUM (洛谷 SP5971、SPOJ LCMSUM "LCM Sum" の写し)
//
// 提出は次を実装する。
//   vector<unsigned long long> run(const vector<unsigned long long>& ns);
//
// T 個の n を受け、Σ_{i=1}^{n} lcm(i, n) を順に返す。1 <= T <= 3×10^5、1 <= n <= 10^6。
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
  const auto r = run(ns);
  auto t1 = chrono::steady_clock::now();

  print_all(r);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
