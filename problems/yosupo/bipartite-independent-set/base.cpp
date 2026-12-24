// https://judge.yosupo.jp/problem/bipartite_independent_set
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int l, int r, const vector<array<int, 2>> &edges);
//     void run();                   // 最大独立集合を求める
//     vector<int> answer() const;   // 集合の頂点の番号 (左の頂点は a、右の頂点は l + b)
//   };
//
// 左の頂点は [0, l)、右の頂点は [0, r) で番号を分けて渡す。答えは一意でないので判定はチェッカに任せる。
// bipartitematching と同じく、構築と run を測る。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int l, r, m;
  must_scan(scanf("%d %d %d", &l, &r, &m), 3);
  vector<array<int, 2>> edges(m);
  for (auto &e : edges) must_scan(scanf("%d %d", &e[0], &e[1]), 2);

  auto t0 = chrono::steady_clock::now();
  Solver sol(l, r, edges);
  sol.run();
  auto t1 = chrono::steady_clock::now();

  auto ans = sol.answer();
  string out = to_string(ans.size());
  out += '\n';
  out.reserve(ans.size() * 7 + out.size());
  for (size_t i = 0; i < ans.size(); ++i) {
    if (i) out += ' ';
    out += to_string(ans[i]);
  }
  out += '\n';
  fwrite(out.data(), 1, out.size(), stdout);

  // 出力の整形まで含めたピークを読みたいので、計測値は最後に出す。
  report_metrics(
      (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
