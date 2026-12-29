// https://www.spoj.com/problems/FACTMODP/
//
// N! を素数 P で割った余りを求める。テストケースは T 個 (T <= 10^5、0 <= N <= 10^11、2 <= P <= 10^11、各ファイルで √P の和は 320000 以下)。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(const vector<array<u64, 2>> &queries);  // queries[i] = {N, P}。計測区間の外。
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
  vector<array<u64, 2>> queries(t);
  for (auto &q : queries) must_scan(scanf("%llu %llu", &q[0], &q[1]), 2);

  Solver sol(queries);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  string out;
  for (const u64 v : sol.answer()) out += to_string(v) + '\n';
  fwrite(out.data(), 1, out.size(), stdout);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
