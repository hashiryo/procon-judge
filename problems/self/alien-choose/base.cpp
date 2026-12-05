// 長さ n の非負整数列 a から、ちょうど k 個を、どの 2 つも添字が 3 以上離れるように選ぶ。
// 選んだ要素の和の最小値を答える。選べないときは -1。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, int k, const vector<long long> &a);
//     void run();                  // ここだけ測る
//     long long answer() const;    // 最小値。選べないときは -1
//   };
//
// 1 <= n <= 2 * 10^5、0 <= k <= n、0 <= a[i] <= 10^9。k 個選べるのは k <= ceil(n / 3) のときだけ。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, k;
  must_scan(scanf("%d %d", &n, &k), 2);
  vector<long long> a(n);
  for (auto &x : a) must_scan(scanf("%lld", &x), 1);

  Solver sol(n, k, a);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  printf("%lld\n", sol.answer());
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
