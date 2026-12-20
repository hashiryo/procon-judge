// 最小支配集合 (自作、速さの測定用)。
//
// 提出は次を実装する。
//   std::vector<int> solve(int n, const std::vector<std::pair<int, int>> &edges);
//
// n 頂点の無向グラフで、edges は辺 {u, v} の列。自己ループと多重辺があってよい (自己ループは無視し、
// 多重辺は 1 本と同じに扱う)。どの頂点 v についても v 自身か v の隣の頂点が選んだ集合に入る、大きさが
// 最小の頂点の集合を返す。選ぶ順番は問わない。ハーネスは返された集合を確かめ (番号の範囲、重複がないこと、
// すべての頂点を支配すること)、正しければ頂点の数を、正しくなければ invalid を出力する。
//
// 1 つの入力の形は
//   n M
//   u_0 v_0
//   ...
// で、0 <= n <= 500、0 <= M <= 20000。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, M;
  must_scan(scanf("%d %d", &n, &M), 2);
  vector<pair<int, int>> edges(M);
  for (int i = 0; i < M; ++i) must_scan(scanf("%d %d", &edges[i].first, &edges[i].second), 2);

  auto t0 = chrono::steady_clock::now();
  vector<int> res = solve(n, edges);
  auto t1 = chrono::steady_clock::now();

  vector<char> chosen(n, 0), dominated(n, 0);
  bool ok = true;
  for (int v : res) {
    if (v < 0 || v >= n || chosen[v]) {
      ok = false;
      break;
    }
    chosen[v] = 1;
    dominated[v] = 1;
  }
  if (ok)
    for (auto [u, v] : edges) {
      if (u == v) continue;
      if (chosen[u]) dominated[v] = 1;
      if (chosen[v]) dominated[u] = 1;
    }
  if (ok)
    for (int v = 0; v < n; ++v)
      if (!dominated[v]) ok = false;
  string out = ok ? to_string(res.size()) + "\n" : "invalid\n";
  fputs(out.c_str(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
