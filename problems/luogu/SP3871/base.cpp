// https://hydro.ac/p/spoj-GCDEX (洛谷 SP3871、SPOJ GCDEX "GCD Extreme" の写し)
//
// 提出は次を実装する。
//   vector<unsigned long long> run(const vector<unsigned long long>& ns);
//
// 0 で終わる N の列を受け、G(N) = Σ_{1 <= i < j <= N} gcd(i, j) を順に返す。
// 1 < N < 10^6 + 1 で、N の個数は 2×10^4 まで。答えは 64 bit の符号付き整数に収まる。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  vector<u64> ns;
  for (u64 n; (n = (u64)fs.next_int()) != 0;) ns.push_back(n);

  auto t0 = chrono::steady_clock::now();
  const auto r = run(ns);
  auto t1 = chrono::steady_clock::now();

  print_all(r);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
