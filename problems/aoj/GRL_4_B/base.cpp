// Topological Sort (AOJ GRL_4_B)。DAG を受け、トポロジカル順の頂点の並びを返す。
//
// 提出は次を実装する。
//   std::vector<int> run(int n, const std::vector<std::pair<int, int>> &edges);
//
// 1 行目に |V| |E|。続く |E| 行に s_i t_i (0 <= s_i, t_i < |V|、s_i -> t_i)。
// グラフは DAG で、多重辺と自己ループは無い。制約は 1 <= |V| <= 10^4、0 <= |E| <= 10^5。
// 答えは 1 つに決まらないので、checker.cpp が「[0, n) の順列で、どの辺 (u, v) でも
// u が v より前」を確かめる。ハーネスは返した並びを 1 行 1 個で書く。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  vector<pair<int, int>> edges(m);
  for (auto &e : edges) must_scan(scanf("%d %d", &e.first, &e.second), 2);

  auto t0 = chrono::steady_clock::now();
  const vector<int> order = run(n, edges);
  auto t1 = chrono::steady_clock::now();

  print_all(order);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
