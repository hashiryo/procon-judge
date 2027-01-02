// 点の集合の Delaunay 三角形分割の辺 (自作)。delaunay_edges と regular_triangulation_edges (重み 0) を比べる。
//
// 提出は次を実装する。
//   struct Solver {
//     explicit Solver(const vector<array<i64, 2>> &ps);
//     void run();
//     vector<pair<int, int>> edges() const;
//   };
// 入力は N と、続く N 行の x y。辺の向きと順をそろえて、本数と 2 本のハッシュを出す。
#include "pj.hpp"
#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP
signed main() {
  int n;
  must_scan(scanf("%d", &n), 1);
  vector<array<i64, 2>> ps(n);
  for (int i = 0; i < n; ++i) must_scan(scanf("%lld %lld", &ps[i][0], &ps[i][1]), 2);
  Solver sol(ps);
  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();
  vector<pair<int, int>> es = sol.edges();
  for (auto &e : es)
    if (e.first > e.second) swap(e.first, e.second);
  sort(es.begin(), es.end());
  u64 h1 = 1469598103934665603ull, h2 = 0x9e3779b97f4a7c15ull;
  for (auto [u, v] : es) {
    h1 ^= (u64)(u + 1) * 0x9e3779b97f4a7c15ull + ((u64)(v + 1) << 1);
    h1 *= 1099511628211ull;
    h2 = h2 * 1000003ull + (u64)(u + 1) * 1000000007ull + (u64)(v + 1);
    h2 ^= h2 >> 29;
  }
  printf("%zu %llu %llu\n", es.size(), (unsigned long long)h1, (unsigned long long)h2);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
  return 0;
}
