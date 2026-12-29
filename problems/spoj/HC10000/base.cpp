// https://www.spoj.com/problems/HC10000/
//
// Hofstadter–Conway の列 a_1 = a_2 = 1、a_n = a_{a_{n-1}} + a_{n-a_{n-1}} (n >= 3) の和 S(n) = a_1 + ... + a_n を 10^9 で割った
// 余りを求める。テストケースは T 個 (T <= 10^4、1 <= n <= 10^18)。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(const vector<u64> &ns);  // 計測区間の外。
//     void run();                     // ここだけ測る。
//     const vector<u64> &answer() const;
//   };
// テストデータは自作 (gen.py)。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/pascal.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  vector<u64> ns(t);
  for (auto &n : ns) must_scan(scanf("%llu", &n), 1);

  Solver sol(ns);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  string out;
  for (const u64 v : sol.answer()) out += to_string(v) + '\n';
  fwrite(out.data(), 1, out.size(), stdout);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
