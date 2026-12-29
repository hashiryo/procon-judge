// https://www.spoj.com/problems/GRIDSUM3/
//
// k×k のマス目の各マスに a 以上 b 以下の整数を置き、どの 2×2 の部分の和も n にする置き方の数を 479001600 で割った余りを求める。
// テストケースは T 個 (T <= 10^4、2 <= k <= 5、0 <= a <= b <= 5 * 10^8、0 <= n <= 2 * 10^9)。入力の行は k a b n の順。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(const vector<Query> &queries);  // 計測区間の外。
//     void run();                            // ここだけ測る。
//     const vector<u64> &answer() const;
//   };
// テストデータは自作 (gen.py)。
#include "pj.hpp"

struct Query {
  int k; long long a, b, n;
};

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  vector<Query> queries(t);
  for (auto &q : queries) must_scan(scanf("%d %lld %lld %lld", &q.k, &q.a, &q.b, &q.n), 4);

  Solver sol(queries);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  string out;
  for (const u64 v : sol.answer()) out += to_string(v) + '\n';
  fwrite(out.data(), 1, out.size(), stdout);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
