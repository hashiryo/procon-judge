// https://codeforces.com/contest/2204/problem/G
//
// n 行 m 列のマス目で、駒は (1, 1) から始め、左右と下へ動ける (マス目の外へは出ない)。何回動かしてもよい。
// 駒が 1 回以上訪れたマスの集合を経路とする。ありうる経路の数を mod で割った余りを答える。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, int m, u32 mod);  // 計測区間の外。
//     void run();                     // ここだけ測る。
//     u32 answer() const;
//   };
// テストデータは自作 (gen.py)。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m;
  u32 mod;
  must_scan(scanf("%d %d %u", &n, &m, &mod), 3);

  Solver sol(n, m, mod);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  printf("%u\n", sol.answer());

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
