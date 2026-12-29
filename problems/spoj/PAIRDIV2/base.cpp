// https://www.spoj.com/problems/PAIRDIV2/
//
// 1 <= x <= a、1 <= y <= b で、xy が N で割り切れる整数の組 (x, y) の数を 10^9 で割った余りを求める。
// テストケースは T 個 (T <= 100、1 <= N, a, b <= 10^18、N の素因数は 10^5 以下)。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(const vector<array<u64, 3>> &queries);  // queries[i] = {N, a, b}。計測区間の外。
//     void run();                                    // ここだけ測る。
//     const vector<u64> &answer() const;
//   };
// テストデータは自作 (gen.py)。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  vector<array<u64, 3>> queries(t);
  for (auto &q : queries) must_scan(scanf("%llu %llu %llu", &q[0], &q[1], &q[2]), 3);

  Solver sol(queries);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  string out;
  for (const u64 v : sol.answer()) out += to_string(v) + '\n';
  fwrite(out.data(), 1, out.size(), stdout);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
