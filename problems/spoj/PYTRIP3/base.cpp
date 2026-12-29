// https://www.spoj.com/problems/PYTRIP3/
//
// a^2 + b^2 = c^2 を満たす正の整数の組 {a, b, c} のうち、c <= N のものの数を求める (1 <= N <= 1234567891011)。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(u64 n);  // 計測区間の外。
//     void run();     // ここだけ測る。
//     u64 answer() const;
//   };
// テストデータは自作 (gen.py)。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  u64 n;
  must_scan(scanf("%llu", &n), 1);

  Solver sol(n);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  printf("%llu\n", sol.answer());

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
