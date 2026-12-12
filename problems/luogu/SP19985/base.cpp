// https://hydro.ac/p/spoj-GCDEX2 (洛谷 SP19985、SPOJ GCDEX2 "GCD Extreme (hard)" の写し)
//
// 提出は次を実装する。
//   vector<unsigned long long> run(const vector<unsigned long long>& ns);
//
// T 個の N (T <= 10^4、1 <= N <= 235711131719) を受け、
// G(N) = Σ_{1 <= i < j <= N} gcd(i, j) を 2^64 で割った余りを順に返す。
// G(N) = Σ_{d=1}^{N} d (Φ(⌊N/d⌋) - 1) で、Φ は L = 2×10^7 まで篩い、
// その先は Φ(v) = v(v+1)/2 - Σ_{d=2}^{v} Φ(⌊v/d⌋) を商の区間でまとめてメモしながら求める。
// 和は 128 bit で持ち、最後に 64 bit に切り詰めて 2^64 で割った余りにする。
// 例は (1, 4, 100, 10^6, 10^11) で (0, 7, 13015, 4071628673912, 5482289417216306300)。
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
