// https://www.spoj.com/problems/LUDIC2/
//
// Ludic 数は、2, 3, 4, ... の列から「先頭 L を取り、先頭から L 個おきに消す (L も消える)」を繰り返したときの L と、1。
// N 以下の Ludic 数の個数を求める (1 <= N <= 10^11、入力は N を 1 つ)。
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
