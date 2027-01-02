// 0-1 ナップサック (自作)。n と容量を振り、Knapsack (半分全列挙) と knapsack_dp (DP) を同じ入力で比べる。
//
// 提出は次を実装する。
//   long long run(const vector<long long> &v, const vector<long long> &w, long long cap);
// 品物 i は価値 v[i]、重さ w[i]。重さの合計が cap 以下になる選び方の価値の最大値を返す
// (何も選ばない 0 とも比べる)。入力は「n cap」の 1 行と、n 行の「v w」。
#include "pj.hpp"
#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP
signed main() {
  int n;
  long long cap;
  must_scan(scanf("%d %lld", &n, &cap), 2);
  vector<long long> v(n), w(n);
  for (int i = 0; i < n; ++i) must_scan(scanf("%lld %lld", &v[i], &w[i]), 2);
  auto t0 = chrono::steady_clock::now();
  const long long ans = run(v, w, cap);
  auto t1 = chrono::steady_clock::now();
  printf("%lld\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
  return 0;
}
