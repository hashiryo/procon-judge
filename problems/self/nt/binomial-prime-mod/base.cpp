// 二項係数 (法 999983 固定、自作)。問いの数を振って、Factorial / FactorialLarge / BinomialCoefficient を比べる。
//
// 提出は次を実装する。
//   vector<unsigned> run(const vector<unsigned> &ns, const vector<unsigned> &rs);
// 戻り値の i 番目は ns[i] C rs[i] mod 999983。
#include "pj.hpp"
#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP
signed main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  vector<u32> ns(t), rs(t);
  for (int i = 0; i < t; ++i) must_scan(scanf("%u %u", &ns[i], &rs[i]), 2);
  auto t0 = chrono::steady_clock::now();
  const vector<u32> ans = run(ns, rs);
  auto t1 = chrono::steady_clock::now();
  print_all(ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
  return 0;
}
