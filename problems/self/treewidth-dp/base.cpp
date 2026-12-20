// 木幅 2 以下のグラフの独立集合の数と c 色の塗り分けの数 (自作、速さの測定用)。
//
// 提出は次を実装する。
//   std::pair<int, int> solve(int n, const std::vector<std::array<int, 2>> &es, int c,
//                             const std::vector<int> &bag_start,
//                             const std::vector<int> &bag_vertex,
//                             const std::vector<std::array<int, 2>> &tree_edges);
//
// n 頂点の無向グラフの辺の並び es、c 色の塗り分けの色数 c、木分解 (袋の表と袋の木の辺) を受け、
// 空集合を含む独立集合の数と c 色の塗り分けの数 (隣り合う 2 頂点が同じ色にならない塗り分けで、色の名前は
// 区別する) を mod 998244353 で求め、この順の組で返す。頂点は 0 から n-1。自己ループは無視し、多重辺は
// 1 本として扱う。袋は n 個で、袋 u の頂点は bag_vertex[bag_start[u]] から bag_vertex[bag_start[u + 1] - 1]。
// 袋の大きさは 1 から 3 で、袋の木の根は袋 0。tree_edges は (親, 子) の組で、n - 1 本ある。
// 入力のグラフは木幅 2 以下で、袋と木の辺はそのグラフの正しい木分解 (すべての辺がどこかの袋に入り、頂点を
// 含む袋が袋の木の上で連結) である。
// 1 つの入力の形は
//   n m c
//   u_0 v_0
//   ...
//   u_{m-1} v_{m-1}
//   (袋 u: s v_0 ... v_{s-1})      n 行
//   (袋の木の辺: 親 子)            n - 1 行
// で、0 <= n <= 100000、0 <= m <= 2n、1 <= c <= 4、0 <= u_i, v_i < n。本番のケースの c は 3 か 4。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner in;
  const int n = in.next_i32();
  const int m = in.next_i32();
  const int c = in.next_i32();
  if (!(0 <= n && n <= 100000 && 0 <= m && m <= 2 * n && 1 <= c && c <= 4)) {
    fprintf(stderr, "input error: n = %d, m = %d, c = %d\n", n, m, c);
    return 1;
  }
  vector<array<int, 2>> es(m);
  for (int i = 0; i < m; ++i) {
    es[i] = {in.next_i32(), in.next_i32()};
    if (!(0 <= es[i][0] && es[i][0] < n && 0 <= es[i][1] && es[i][1] < n)) {
      fprintf(stderr, "input error: edge (%d, %d) out of range\n", es[i][0], es[i][1]);
      return 1;
    }
  }
  vector<int> bag_start(n + 1);
  vector<int> bag_vertex;
  bag_vertex.reserve(3 * n);
  for (int u = 0; u < n; ++u) {
    bag_start[u] = (int)bag_vertex.size();
    const int s = in.next_i32();
    if (!(1 <= s && s <= 3)) {
      fprintf(stderr, "input error: bag %d has size %d\n", u, s);
      return 1;
    }
    for (int i = 0; i < s; ++i) {
      const int v = in.next_i32();
      if (!(0 <= v && v < n)) {
        fprintf(stderr, "input error: bag %d has vertex %d out of range\n", u, v);
        return 1;
      }
      bag_vertex.push_back(v);
    }
  }
  bag_start[n] = (int)bag_vertex.size();
  vector<array<int, 2>> tree_edges(n > 0 ? n - 1 : 0);
  for (int i = 0; i + 1 < n; ++i) {
    tree_edges[i] = {in.next_i32(), in.next_i32()};
    if (!(0 <= tree_edges[i][0] && tree_edges[i][0] < n && 0 <= tree_edges[i][1] && tree_edges[i][1] < n)) {
      fprintf(stderr, "input error: tree edge (%d, %d) out of range\n", tree_edges[i][0], tree_edges[i][1]);
      return 1;
    }
  }

  auto t0 = chrono::steady_clock::now();
  auto res = solve(n, es, c, bag_start, bag_vertex, tree_edges);
  auto t1 = chrono::steady_clock::now();
  const long long ns = (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count();

  printf("%d %d\n", res.first, res.second);
  report_metrics(ns);
  return 0;
}
