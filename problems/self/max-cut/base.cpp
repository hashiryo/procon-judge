// 最大カット (自作、速さの測定用)。
//
// 提出は次を実装する。
//   int solve(int n, const vector<array<int, 2>> &es);
//
// n 頂点の無向グラフの辺の並び es を受け、最大カットの大きさ (頂点を 2 つの集合に分けたとき、
// 両方にまたがる辺の数の最大) を返す。頂点は 0 から n-1。自己ループは無視し、多重辺は 1 本として扱う。
// ハーネスは計測区間の中で solve を 1 回呼び、返った数を 1 行に出す。
// 1 つの入力の形は
//   n m
//   u_0 v_0
//   ...
// で、0 <= n <= 36、0 <= m <= n(n-1)/2、0 <= u_i, v_i < n。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner in;
  const int n = in.next_i32();
  const int m = in.next_i32();
  vector<array<int, 2>> es(m);
  for (int i = 0; i < m; ++i) es[i] = {in.next_i32(), in.next_i32()};
  if (!(0 <= n && n <= 36 && 0 <= m && m <= n * (n - 1) / 2)) {
    fprintf(stderr, "input error: n = %d, m = %d\n", n, m);
    return 1;
  }
  for (const auto &e : es) {
    if (!(0 <= e[0] && e[0] < n && 0 <= e[1] && e[1] < n)) {
      fprintf(stderr, "input error: edge (%d, %d) out of range\n", e[0], e[1]);
      return 1;
    }
  }

  auto t0 = chrono::steady_clock::now();
  int ans = solve(n, es);
  auto t1 = chrono::steady_clock::now();
  const long long ns = (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count();

  printf("%d\n", ans);
  report_metrics(ns);
  return 0;
}
