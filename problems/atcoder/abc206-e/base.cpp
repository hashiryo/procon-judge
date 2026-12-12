// https://atcoder.jp/contests/abc206/tasks/abc206_e (ABC 206 E「Divide Both」)
//
// 提出は次を実装する。
//   unsigned long long run(int l, int r);
//
// L、R (1 <= L <= R <= 10^6) を読み、L <= x, y <= R で gcd(x, y) != 1、x/gcd(x, y) != 1、
// y/gcd(x, y) != 1 を満たす組 (x, y) の個数を返す。答えは 2^64 未満 (最大で 3.9*10^11 ほど)。
// テストデータは自作 (AtCoder は公開していない) の 14 ケース。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int l = fs.next_i32();
  const int r = fs.next_i32();

  auto t0 = chrono::steady_clock::now();
  const unsigned long long ans = run(l, r);
  auto t1 = chrono::steady_clock::now();

  printf("%llu\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
