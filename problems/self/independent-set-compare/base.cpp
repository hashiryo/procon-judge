// 最大独立集合の大きさ (自作)。疎と密のグラフで、clique (補グラフの最大クリーク) と
// max_independent_set_sparse (branch-and-reduce) を同じ入力で比べる。
//
// 提出は次を実装する。
//   vector<int> solve(int n, const vector<array<int, 2>> &es);
// ハーネスは計測区間のあとに、返した頂点の列が範囲内・重複なし・独立であることを確かめ、その大きさを出す。
#include "pj.hpp"
#include <algorithm>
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
  if (!(0 <= n && n <= 200 && 0 <= m && m <= 20000)) {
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
  vector<int> sol = solve(n, es);
  auto t1 = chrono::steady_clock::now();
  const long long ns = (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count();
  vector<char> used(n, 0);
  const char *msg = nullptr;
  for (int v : sol) {
    if (!(0 <= v && v < n)) {
      msg = "vertex out of range";
      break;
    }
    if (used[v]) {
      msg = "duplicate vertex";
      break;
    }
    used[v] = 1;
  }
  if (!msg) {
    for (const auto &e : es) {
      const int u = e[0], v = e[1];
      if (u == v) continue;
      if (used[u] && used[v]) {
        msg = "not independent";
        break;
      }
    }
  }
  if (msg) {
    printf("invalid\n");
    fprintf(stderr, "invalid: %s\n", msg);
  } else {
    printf("%d\n", (int)sol.size());
  }
  report_metrics(ns);
  return 0;
}
