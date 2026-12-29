// https://www.spoj.com/problems/PCOPTRIP/
//
// 1 <= a, b, c <= N の組 (a, b, c) で、どの 2 つも互いに素なものの数を求める。
// テストケースは T 個 (T <= 500、N <= 10^5、N の和は 10^5 以下)。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(const vector<int> &ns);  // 計測区間の外。
//     void run();                     // ここだけ測る。
//     const vector<long long> &answer() const;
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
  vector<int> ns(t);
  for (auto &n : ns) must_scan(scanf("%d", &n), 1);

  Solver sol(ns);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  string out;
  for (const long long v : sol.answer()) out += to_string(v) + '\n';
  fwrite(out.data(), 1, out.size(), stdout);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
