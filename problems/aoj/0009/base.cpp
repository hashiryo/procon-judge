// https://onlinejudge.u-aizu.ac.jp/problems/0009 (Prime Number)
//
// 提出は次を実装する。
//   vector<unsigned long long> run(const vector<unsigned long long>& ns);
//
// n の列 (1 <= n <= 999999、30 個以下、個数は与えられずファイルの終わりまで) を読み、
// n 以下の素数の個数を n の順に返す。ハーネスが 1 行 1 個で書く。
// 例は 10、3、11 で 4、2、5。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  vector<u64> ns;
  for (int n; scanf("%d", &n) == 1;) ns.push_back((u64)n);

  auto t0 = chrono::steady_clock::now();
  const vector<u64> r = run(ns);
  auto t1 = chrono::steady_clock::now();

  print_all(r);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
