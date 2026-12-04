// https://judge.yosupo.jp/problem/static_range_inversions_query
//
// 提出は次を実装する。
//   struct Solver {
//     explicit Solver(const vector<int> &a);  // 列から作る。計測区間の中。
//     long long query(int l, int r);          // a[l, r) の転倒数。0 <= l < r <= N
//   };
//
// 構築とクエリの両方を計測区間に入れる。クエリは 1 つずつ渡し、その場で答えさせる。先のクエリを読んで
// まとめて解く実装 (Mo、右端の順に並べて掃くなど) はここでは比べない。n, q は 10^5 以下、0 <= a[i] <= 10^9。
// 同じテストデータを、raw の問題 yosupo-static-range-inversions-query (Mo) でも使っている。
// 設計は algo-notes の notes/non-monoid-range-queries.md。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, q;
  must_scan(scanf("%d %d", &n, &q), 2);
  vector<int> a(n);
  for (auto &x : a) must_scan(scanf("%d", &x), 1);
  vector<array<int, 2>> qs(q);
  for (auto &e : qs) must_scan(scanf("%d %d", &e[0], &e[1]), 2);

  vector<long long> ans(q);

  auto t0 = chrono::steady_clock::now();
  Solver s(a);
  for (int i = 0; i < q; ++i) ans[i] = s.query(qs[i][0], qs[i][1]);
  auto t1 = chrono::steady_clock::now();

  print_all(ans);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
