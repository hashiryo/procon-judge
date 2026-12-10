// https://loj.ac/p/6268 (「分拆数」)
//
// 提出は次を実装する。
//   vector<unsigned long long> run(int n);
//
// n (1 <= n <= 10^5) を受け、分割数 f(1), ..., f(n) を 998244353 で割った余りを順に返す。
// f(k) は k を順序を区別せずに 1 以上の和に分ける分け方の数。f(0) = 1 は返さない。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n;
  must_scan(scanf("%d", &n), 1);

  auto t0 = chrono::steady_clock::now();
  const vector<u64> r = run(n);
  auto t1 = chrono::steady_clock::now();

  print_all(r);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
