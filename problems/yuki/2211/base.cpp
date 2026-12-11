// https://yukicoder.me/problems/no/2211 (Frequency Table of GCD)
//
// 提出は次を実装する。
//   vector<unsigned long long> run(const vector<unsigned int>& a, unsigned long long m);
//
// 長さ N の整数列 A (1 <= A_i <= M) を受け、k = 1, ..., M について、gcd が k になる
// 長さ 1 以上の部分列の個数を 998244353 で割った余りを、M 行で返す。
// 1 <= N, M <= 2×10^5。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int n = fs.next_i32();
  const u64 m = (u64)fs.next_int();
  vector<unsigned> a(n);
  for (auto &x : a) x = (unsigned)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const auto r = run(a, m);
  auto t1 = chrono::steady_clock::now();

  print_all(r);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
