// https://codeforces.com/contest/643/problem/F
//
// 熊が n 匹いて、寝る場所が p 個ある。i 晩の宴で、熊がワインの樽を必ず見つけられる樽の数の最大を R_i とする。
// i = 1..q の (i R_i mod 2^32) の排他的論理和を答える。
// R_i は、眠る熊を k 匹選び (k は min(p, n - 1) 以下)、眠る晩を i 通りから選ぶ場合の数の和 Σ C(n, k) i^k になる。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(u32 n, u32 p, u32 q);  // 計測区間の外。
//     void run();                   // ここだけ測る。
//     u32 answer() const;
//   };
// テストデータは自作 (gen.py)。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  u32 n, p, q;
  must_scan(scanf("%u %u %u", &n, &p, &q), 3);

  Solver sol(n, p, q);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  printf("%u\n", sol.answer());

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
