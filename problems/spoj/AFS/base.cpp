// https://hydro.ac/p/spoj-AFS (SPOJ AFS "Amazing Factor Sequence")
//
// 提出は次を実装する。
//   std::vector<unsigned long long> run(const std::vector<unsigned long long>& ns);
//
// T 個の N (1 < N < 10^6) を受け、a[N] = Σ_{k=1}^{N} s1(k) を順に返す。s1(k) は k の真の
// 約数 (k 自身を除く正の約数) の和で、a[N] = Σ_{i=1}^{N} σ(i) − N(N+1)/2 になる。
// 答えは 64 bit に収まる (N = 10^6 で 8.2×10^11)。
// 入力は 1 行目に T (<= 100)、続く T 行に N。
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
