// 階乗 (法 998244353、自作)。n の大きさと問いの数を振って、Factorial / FactorialLarge /
// factorial_mod_prime_power を同じ入力で比べる。
//
// 提出は次を実装する。
//   vector<unsigned> run(const vector<unsigned> &ns);
// 戻り値の i 番目は ns[i]! mod 998244353。入力は T、次に T 個の n。
#include "pj.hpp"
#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP
signed main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  vector<u32> ns(t);
  for (int i = 0; i < t; ++i) must_scan(scanf("%u", &ns[i]), 1);
  auto t0 = chrono::steady_clock::now();
  const vector<u32> ans = run(ns);
  auto t1 = chrono::steady_clock::now();
  print_all(ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
  return 0;
}
