// 疎なグラフの最大独立集合 (自作、速さの測定用)。
//
// 提出は次を実装する。
//   vector<int> solve(int n, const vector<array<int, 2>> &es);
//
// n 頂点の無向グラフの辺の並び es を受け、最大独立集合を 1 つ返す。頂点は 0 から n-1。
// 自己ループは無視し、多重辺は 1 本として扱う。独立集合はどの 2 頂点の間にも辺が無い頂点の集合で、
// その大きさが最大のものを返す。返す列の並びは自由。
// ハーネスは計測区間のあとに、返した頂点の列を確かめる。
//   - どの頂点も 0 <= v < n で、同じ頂点が 2 回無いこと。
//   - どの 2 頂点の間にも辺が無いこと (独立であること)。
// どれかが破れていたら invalid と出す。通れば頂点の数を 1 行に出す。
// 1 つの入力の形は
//   n m
//   u_0 v_0
//   ...
// で、0 <= n <= 100000、0 <= m <= 200000、0 <= u_i, v_i < n。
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
  if (!(0 <= n && n <= 100000 && 0 <= m && m <= 200000)) {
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
    report_metrics(ns);
    return 0;
  }
  printf("%d\n", (int)sol.size());
  report_metrics(ns);
  return 0;
}
