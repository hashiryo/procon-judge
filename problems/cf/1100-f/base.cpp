// https://codeforces.com/contest/1100/problem/F
//
// 長さ n の列と q 個の区間 [l, r] を受け、区間の値からいくつか (0 個でもよい) を選んだ XOR の最大を区間ごとに答える。
//
// 提出は次を実装する。区間は 0 始まりの半開区間 [l, r) にして渡す。
//   struct Solver {
//     Solver(const vector<u32>& c, const vector<pair<int, int>>& queries);  // 計測区間の外。
//     void run();                                                          // ここだけ測る (前計算と全部の問い)。
//     const vector<u32>& answers() const;                                  // 問いの順。
//   };
// テストデータは自作 (gen.py)。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n;
  must_scan(scanf("%d", &n), 1);
  vector<u32> c(n);
  for (auto &x : c) must_scan(scanf("%u", &x), 1);
  int q;
  must_scan(scanf("%d", &q), 1);
  vector<pair<int, int>> queries(q);
  for (auto &[l, r] : queries) must_scan(scanf("%d %d", &l, &r), 2), --l;

  Solver sol(c, queries);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  for (const u32 x : sol.answers()) printf("%u\n", x);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
