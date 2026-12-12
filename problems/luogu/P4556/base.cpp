// 【模板】线段树合并 / [Vani 有约会] 雨天的尾巴 (洛谷 P4556)
//
// n 頂点の木と m 回の配布。1 回の配布は、頂点 x と y の間の道の上の各頂点に、種類 z の食料を 1 袋置く。
// すべての配布のあと、頂点ごとに一番多く置かれた種類を答える。同じ数なら番号の小さい種類を選び、
// 1 袋も無ければ 0 を答える。1 <= n, m <= 10^5、1 <= z <= 10^5、頂点の番号は 1 始まり。
// 問題文は Hydro の写しで読んだ (洛谷のページは開けない)。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<pair<int, int>> &edges);  // 木だけを受け取る。構築はしない。
//     vector<int> run(const vector<array<int, 3>> &qs);    // ここだけ測る。qs は (x, y, z) で、x と y は 0 始まり。
//   };
//   run は頂点 0 から n - 1 の答え (種類の番号。無ければ 0) を順に返す。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner in;
  const int n = in.next_i32(), m = in.next_i32();
  vector<pair<int, int>> edges(n - 1);
  for (auto &[a, b] : edges) a = in.next_i32() - 1, b = in.next_i32() - 1;
  vector<array<int, 3>> qs(m);
  for (auto &e : qs) e[0] = in.next_i32() - 1, e[1] = in.next_i32() - 1, e[2] = in.next_i32();

  Solver sol(n, edges);
  auto t0 = chrono::steady_clock::now();
  vector<int> ans = sol.run(qs);
  auto t1 = chrono::steady_clock::now();

  print_all(ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
