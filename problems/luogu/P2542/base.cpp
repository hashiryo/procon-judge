// https://www.luogu.com.cn/problem/P2542 [AHOI2005] 航线规划
//
// n 頂点 m 辺の無向グラフに、次の操作が順に来る。
//   0 u v: u と v の辺を 1 本削除する (その時点でその辺があることが保証される)
//   1 u v: u と v のどの経路も通る辺の本数 (二辺連結成分に縮めた木の、u と v の間の辺の数) を出す
// 入力は n、m、m 本の辺 (1 始まり)、そのあとに操作が並び、-1 だけの行で終わる。
// 1 < n < 3e4、1 < m < 1e5、q <= 4e4 で、どの時点でもグラフは連結である。
//
// 提出は次を実装する。
//   struct Solver {
//     explicit Solver(int n);
//     vector<int> solve(const vector<array<int, 2>> &edges,
//                       const vector<array<int, 3>> &ops);  // {種類, u, v}。0 = 削除、1 = クエリ
//   };
// 出力はクエリの順の答え。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  vector<array<int, 2>> edges(m);
  for (auto &e : edges) must_scan(scanf("%d %d", &e[0], &e[1]), 2), --e[0], --e[1];

  vector<array<int, 3>> ops;
  for (;;) {
    int op;
    must_scan(scanf("%d", &op), 1);
    if (op == -1) break;
    array<int, 3> e;
    e[0] = op;
    must_scan(scanf("%d %d", &e[1], &e[2]), 2), --e[1], --e[2];
    ops.push_back(e);
  }

  auto t0 = chrono::steady_clock::now();
  Solver s(n);
  const vector<int> ans = s.solve(edges, ops);
  auto t1 = chrono::steady_clock::now();

  print_all(ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
