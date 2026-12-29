// https://www.spoj.com/problems/EXLAGFIB/
//
// a_n は、n < k - 1 で 0、a_{k-1} = 1、n >= k で a_n = b a_{n-j} + c a_{n-k}。a_n を 1000000037 (= 421 × 563 × 4219) で割った余りを求める。
// テストケースは T 個 (T <= 100、0 <= n <= 10^9、10^5 <= k <= 10^8、1 <= j < k、1 <= b, c <= 10^9)。入力の行は n j k b c の順。
//
// 提出は次を実装する。
//   struct Query {
//     u32 n, j, k, b, c;
//   };
//   struct Solver {
//     Solver(const vector<Query> &queries);  // 計測区間の外。
//     void run();                            // ここだけ測る。
//     const vector<u32> &answer() const;
//   };
// テストデータは自作 (gen.py)。
#include "pj.hpp"

struct Query {
  u32 n, j, k, b, c;
};

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  vector<Query> queries(t);
  for (auto &q : queries) must_scan(scanf("%u %u %u %u %u", &q.n, &q.j, &q.k, &q.b, &q.c), 5);

  Solver sol(queries);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  string out;
  for (const u32 v : sol.answer()) out += to_string(v) + '\n';
  fwrite(out.data(), 1, out.size(), stdout);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
