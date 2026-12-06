// 長さ n の整数列 a から、交わらない空でない部分配列をちょうど k 個選ぶときの和の最大を答える。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, int k, const vector<long long> &a);
//     void run();                  // ここだけ測る
//     long long answer() const;    // 和の最大
//   };
//
// 1 <= n <= 2 * 10^5、0 <= k <= n、-10^9 <= a[i] <= 10^9。答えは |sum| <= 2 * 10^14 に収まる。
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
