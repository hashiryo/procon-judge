// 数列 a (0 <= a_i <= 1000) を、連続する区間に分ける。区間 [i, j) の費用は (S_j - S_i - L)^2 で、
// S は累積和、L は目標の区間和 (0 <= L <= 2 * 10^5)。費用の和の最小を求める。
// dp[j] = min_{i < j} dp[i] + (S_j - S_i - L)^2 で、費用は Monge。オンラインの Monge DP を
// LARSCH で解くか、オンライン・オフライン変換で m をまたぐ遷移を単調な行最小に落として解く。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, i64 target, const vector<i64> &a);
//     void run();          // ここだけ測る。
//     i64 answer() const;
//   };
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n;
  i64 target;
  must_scan(scanf("%d %lld", &n, &target), 2);
  vector<i64> a = read_ints(n);

  Solver sol(n, target, a);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  printf("%lld\n", sol.answer());

  // 出力の整形まで含めたピークを読みたいので、計測値は最後に出す。
  report_metrics(
      (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
