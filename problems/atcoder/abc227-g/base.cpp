// https://atcoder.jp/contests/abc227/tasks/abc227_g
//
// 二項係数 C(N, K) の正の約数の個数を 998244353 で割った余りを出力する。1 <= N <= 10^12、0 <= K <= min(10^6, N)。
// 分子の区間 [N-K+1, N] の整数の素因数分解をまとめて作る部品を比べる。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(u64 n, u64 k);  // 計測区間の外。
//     void run();            // ここだけ測る。
//     unsigned answer() const;
//   };
// テストデータは自作 (gen.py)。AtCoder はテストケースを公開していない。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  unsigned long long n, k;
  must_scan(scanf("%llu %llu", &n, &k), 2);

  Solver sol(n, k);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  printf("%u\n", sol.answer());
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
