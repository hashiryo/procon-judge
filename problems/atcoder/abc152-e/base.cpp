// https://atcoder.jp/contests/abc152/tasks/abc152_e (ABC 152 E「Flatten」)
//
// 提出は次を実装する。
//   long long run(const std::vector<unsigned long long>& a);
//
// N (1 <= N <= 10^4) と A_1 ... A_N (1 <= A_i <= 10^6) を読み、A_i B_i がすべて等しく
// なる正整数 B の和の最小値 (B_i = lcm(A) / A_i) を 10^9+7 で割った余りを返す。
// テストデータは自作 (AtCoder は公開していない) の 16 ケース。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int n = fs.next_i32();
  vector<unsigned long long> a(n);
  for (auto& x : a) x = (unsigned long long)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const long long ans = run(a);
  auto t1 = chrono::steady_clock::now();

  printf("%lld\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
