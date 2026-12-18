// 巡回セールスマン (自作、n <= 20、速さの測定用)。
//
// 提出は次を実装する。
//   int solve(int n, const vector<vector<int>> &dist);
//
// dist[i][j] は i から j への辺の距離で、辺が無い所は INF (1 << 29)。すべての頂点を
// ちょうど 1 度通って 0 に戻る巡回の距離の最小を返す。無ければ -1。
// n = 20 の密な乱択が、状態の数がいちばん多いケース。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  const int INF = 1 << 29;
  vector<vector<int>> dist(n, vector<int>(n, INF));
  for (int i = 0; i < m; ++i) {
    int u, v, w;
    must_scan(scanf("%d %d %d", &u, &v, &w), 3);
    dist[u][v] = w;
  }

  auto t0 = chrono::steady_clock::now();
  const int ans = solve(n, dist);
  auto t1 = chrono::steady_clock::now();

  printf("%d\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
