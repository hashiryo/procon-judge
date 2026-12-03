#include "pj.hpp"
// Library Checker の tree/rooted_tree_topological_order_with_minimum_inversions を、NeoLibrary の
// sidney_decomposition (neo/algo/optimize/sequence/sidney_decomposition.hpp) で解く。根付き木の頂点に
// 2 つの重み c, d があり、親が子より先に来る並べ方のうち、X = Σ_i c[p_i] * (p_i より前の頂点の d の和)
// を最小にするものを求める。比 c/d がいちばん大きい成分を親の成分の直後に併合していく Sidney 分解で、
// ヒープと union-find の O(N log N)。c と d はどちらも総和が 10^9 以下なので、積は long long に収まる。
// 出力は X と並べ方 p (問題の形)。写し (yosupo_264733.cpp) は同じ方法で、併合する成分をセグメント木で選ぶ。
#include "neo/algo/optimize/sequence/sidney_decomposition.hpp"

signed main() {
  int N;
  must_scan(scanf("%d", &N), 1);
  vector<int> par(N, -1);
  for (int i = 1; i < N; i++) must_scan(scanf("%d", &par[i]), 1);
  vector<long long> c(N), d(N);
  for (auto& x : c) must_scan(scanf("%lld", &x), 1);
  for (auto& x : d) must_scan(scanf("%lld", &x), 1);
  auto [ord, x] = sidney_decomposition(par, c, d);
  vector<long long> first = {x};
  print_all(first);
  print_all(ord, ' ');
  return 0;
}
