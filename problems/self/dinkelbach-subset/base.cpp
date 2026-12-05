// n 個の (価値 v, 費用 c) から、ちょうど k 個を選ぶ。(選んだ v の和) / (選んだ c の和) の最大値を答える。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, int k, const vector<pair<long long, long long>> &vc);
//     void run();                     // ここだけ測る
//     long double answer() const;     // 比の最大値
//   };
//
// 1 <= k <= n <= 2 * 10^5、0 <= v[i] <= 10^9、1 <= c[i] <= 10^9。
// 出力は比で、絶対誤差 1e-9 か相対誤差 1e-9 まで許す。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, k;
  must_scan(scanf("%d %d", &n, &k), 2);
  vector<pair<long long, long long>> vc(n);
  for (auto &e : vc) must_scan(scanf("%lld %lld", &e.first, &e.second), 2);

  Solver sol(n, k, vc);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  printf("%.15Lf\n", sol.answer());
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
