// https://judge.yosupo.jp/problem/static_range_lis_query
//
// 提出は次を実装する。
//   struct Solver {
//     explicit Solver(const vector<int> &p);  // 順列から作る。計測区間の中。
//     int query(int l, int r);                // P[l, r) の最長増加部分列の長さ。0 <= l <= r <= N
//   };
//
// 構築とクエリの両方を計測区間に入れる。クエリは 1 つずつ渡し、その場で答えさせる。先のクエリを読んで
// まとめて解く実装 (右端の順に並べて掃くなど) はここでは比べない。n, q は 10^5 以下、P は 0..n-1 の順列。
// 設計は algo-notes の notes/neo-library-algebra.md の末尾と、区間 LIS の記録。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, q;
  must_scan(scanf("%d %d", &n, &q), 2);
  vector<int> p(n);
  for (auto &x : p) must_scan(scanf("%d", &x), 1);
  vector<array<int, 2>> qs(q);
  for (auto &e : qs) must_scan(scanf("%d %d", &e[0], &e[1]), 2);

  vector<int> ans(q);

  auto t0 = chrono::steady_clock::now();
  Solver s(p);
  for (int i = 0; i < q; ++i) ans[i] = s.query(qs[i][0], qs[i][1]);
  auto t1 = chrono::steady_clock::now();

  print_all(ans);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
