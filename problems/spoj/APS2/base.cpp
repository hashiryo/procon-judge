// https://www.spoj.com/problems/APS2/
//
// f(n) を n の最小素因数とし、S(N) = Σ_{2 <= n <= N} f(n) (S(1) = 0) を 2^64 で割った余りを求める。
// テストケースは T 個 (T <= 10^4、1 <= N <= 1234567891011)。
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
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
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
