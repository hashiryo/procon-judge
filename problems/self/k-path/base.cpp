// k 頂点の単純道 (自作、速さの測定用)。
//
// 提出は次を実装する。
//   vector<int> solve(int n, const vector<array<int, 2>> &es, int k);
//
// n 頂点の無向グラフの辺の並び es と整数 k を受け、頂点がちょうど k 個の単純道 (辺が
// k - 1 本) があればその頂点の列を道の順で返し、無ければ空の列を返す。頂点は 0 から n-1。
// 自己ループは無視し、多重辺は 1 本として扱う。
// ハーネスは計測区間の中で solve を 1 回呼び、返った列を計測区間の外で確かめる。
//   - 空の列なら 0 を出す。
//   - 頂点がちょうど k 個で、どの頂点も 0 <= v < n、同じ頂点が 2 回無く、続く 2 頂点の間に
//     辺があれば 1 を出す。
//   - どれかが破れていたら invalid と出す。
// 1 つの入力の形は
//   n m k
//   u_0 v_0
//   ...
// で、0 <= n <= 10000、0 <= m <= 20000、1 <= k <= 6、0 <= u_i, v_i < n。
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
  const int k = in.next_i32();
  vector<array<int, 2>> es(m);
  for (int i = 0; i < m; ++i) es[i] = {in.next_i32(), in.next_i32()};
  if (!(0 <= n && n <= 10000 && 0 <= m && m <= 20000 && 1 <= k && k <= 6)) {
    fprintf(stderr, "input error: n = %d, m = %d, k = %d\n", n, m, k);
    return 1;
  }
  vector<vector<int>> adj(n);
  for (const auto &e : es) {
    const int u = e[0], v = e[1];
    if (!(0 <= u && u < n && 0 <= v && v < n)) {
      fprintf(stderr, "input error: edge (%d, %d) out of range\n", u, v);
      return 1;
    }
    if (u == v) continue;
    adj[u].push_back(v);
    adj[v].push_back(u);
  }
  for (auto &a : adj) {
    sort(a.begin(), a.end());
    a.erase(unique(a.begin(), a.end()), a.end());
  }

  auto t0 = chrono::steady_clock::now();
  vector<int> path = solve(n, es, k);
  auto t1 = chrono::steady_clock::now();
  const long long ns = (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count();

  auto invalid = [&](const char *msg) {
    printf("invalid\n");
    fprintf(stderr, "invalid: %s\n", msg);
    report_metrics(ns);
    exit(0);
  };
  if (path.empty()) {
    printf("0\n");
    report_metrics(ns);
    return 0;
  }
  if ((int)path.size() != k) invalid("path length is not k");
  for (int v : path)
    if (!(0 <= v && v < n)) invalid("vertex out of range");
  {
    vector<int> s = path;
    sort(s.begin(), s.end());
    if (adjacent_find(s.begin(), s.end()) != s.end()) invalid("duplicate vertex in the path");
  }
  for (int i = 1; i < k; ++i) {
    const int u = path[i - 1], v = path[i];
    if (!binary_search(adj[u].begin(), adj[u].end(), v)) invalid("consecutive vertices are not adjacent");
  }
  printf("1\n");
  report_metrics(ns);
  return 0;
}
