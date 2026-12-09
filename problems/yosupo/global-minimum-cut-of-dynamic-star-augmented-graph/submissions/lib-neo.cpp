// Library Checker の graph/global_minimum_cut_of_dynamic_star_augmented_graph を NeoLibrary の部品で解く。
// 方式: Nagamochi–Ibaraki の最小次数順で EVS 木 (極小集合の木) を作り、星の辺の重みの変更を、木の根から葉への
// 道の加算と全体の最小 (HLD と区間加算・区間最小のセグメント木) で捌く。
// EVS 木の節 S について、H の S のカットは cut_G(S) + (S の頂点の星の重みの和) になる。H の最小カットは
// この最小 (根は 0 + 全部の和 = 頂点 N だけのカット) なので、木の各節の値 cut + 部分木の星の重みの和の最小を
// 持てばよい。星の重み a_x を y に変えると、x の先祖の節の値だけが y - a_x だけ変わる。
#include "pj.hpp"

#include <algorithm>
#include <array>
#include <numeric>
#include <utility>
#include <vector>

#include "neo/base/core/graph/adjacency.hpp"
#include "neo/base/ds/range/SegmentTree.hpp"
#include "neo/base/ds/range/segtree/AddMin.hpp"
#include "neo/base/ds/set/DaryHeap.hpp"
#include "neo/base/ds/set/UnionFind.hpp"
#include "neo/base/ds/tree/HeavyLightDecomposition.hpp"

namespace mincut {

struct EvsTree {
  std::vector<int> par;  // 節 → 親 (根は -1)。葉 0..n-1 は G の頂点
  std::vector<i64> cut;  // 節の集合の G でのカットの重み (葉は頂点の次数)
  int root = -1;
};

// G (n 頂点、es は (u, v, w)) の EVS 木を作る。重さ 0 の辺は落とす。
EvsTree build_evs(int n, const std::vector<std::array<i64, 3>> &es) {
  EvsTree tr;
  tr.par.assign(n, -1);
  tr.cut.assign(n, 0);
  // 重さのある辺だけを並べ、隣接 (CSR) を組んでから、併合で書き換える配列に写す。
  std::vector<std::array<int, 2>> uv;
  std::vector<i64> ew;
  std::vector<i64> deg(n, 0);
  for (const auto &e : es) {
    const int u = int(e[0]), v = int(e[1]);
    const i64 w = e[2];
    if (w <= 0 || u == v) continue;
    uv.push_back({u, v}), ew.push_back(w);
    deg[u] += w, deg[v] += w;
  }
  tr.cut = deg;
  if (n <= 1) {
    tr.root = 0;
    return tr;
  }
  const auto csr = build_csr<Dir::both, Arc>(n, uv, [](int i, int, int to) { return Arc{to, i}; });
  std::vector<std::vector<std::pair<int, i64>>> adj(n);
  for (int v = 0; v < n; ++v) {
    adj[v].reserve(csr[v].size());
    for (const Arc &a : csr[v]) adj[v].push_back({a.to, ew[a.id]});
  }
  // 連結成分ごとに、最小次数順で頂点を抜き、最後の 2 つを併合する (Nagamochi–Ibaraki)。
  UnionFind uf(n);
  for (const auto &e : uv) uf.unite(e[0], e[1]);
  std::vector<std::vector<int>> groups(n);
  for (int v = 0; v < n; ++v) groups[uf.find(v)].push_back(v);
  std::vector<int> rep(n), node(n);
  std::iota(rep.begin(), rep.end(), 0);
  std::iota(node.begin(), node.end(), 0);
  std::vector<i64> conn(n, 0);
  std::vector<char> inheap(n, 0);
  DaryHeap<i64> heap(n);
  std::vector<int> active;
  int root = -1;
  auto join = [&](int u, int v, i64 cut) {
    const int p = int(tr.par.size());
    tr.par[u] = p, tr.par[v] = p;
    tr.par.push_back(-1);
    tr.cut.push_back(cut);
    return p;
  };
  for (int g = 0; g < n; ++g) {
    if (groups[g].empty()) continue;
    active = std::move(groups[g]);
    while (active.size() > 1) {
      // 鍵は「残りのグラフでの次数」= deg - (抜いた頂点との結び付き)。抜くたびに隣の鍵を減らす。
      for (const int v : active) conn[v] = 0, inheap[v] = 1, heap.push_or_decrease(v, deg[v]);
      while (heap.size() > 2) {
        const int u = heap.pop().second;
        inheap[u] = 0;
        for (const auto &[x, w] : adj[u]) {
          const int y = rep[x];
          if (y == u || !inheap[y]) continue;
          conn[y] += w;
          heap.push_or_decrease(y, deg[y] - conn[y]);
        }
      }
      int u = heap.pop().second, v = heap.pop().second;
      inheap[u] = inheap[v] = 0;
      // 隣接の小さい方を大きい方へ寄せる。併合の向きは結果を変えないので、大きい方を残す。
      if (adj[u].size() < adj[v].size()) std::swap(u, v);
      i64 between = 0;
      for (const auto &[x, w] : adj[v])
        if (rep[x] == u) between += w;
      for (int x = 0; x < n; ++x)
        if (rep[x] == v) rep[x] = u;
      adj[u].insert(adj[u].end(), adj[v].begin(), adj[v].end());
      std::vector<std::pair<int, i64>>().swap(adj[v]);
      deg[u] = deg[u] + deg[v] - 2 * between;
      node[u] = join(node[u], node[v], deg[u]);
      active.erase(std::find(active.begin(), active.end(), v));
    }
    const int cr = node[active[0]];
    root = root < 0 ? cr : join(root, cr, 0);
  }
  tr.root = root;
  return tr;
}

// 星の重み a とクエリ (x, y) を順に処理して、各クエリのあとの H の最小カットを返す。
std::vector<i64> solve(int n, const std::vector<std::array<i64, 3>> &es, std::vector<i64> a,
                       const std::vector<std::pair<int, i64>> &qs) {
  const EvsTree tr = build_evs(n, es);
  const int V = int(tr.par.size());
  const HeavyLightDecomposition hld(tr.par);
  // 節の値 = cut + 部分木の星の重みの和。子は親より番号が小さいので、番号の小さい順に親へ足せばよい。
  std::vector<i64> sum(V, 0);
  for (int v = 0; v < n; ++v) sum[v] = a[v];
  for (int v = 0; v < V; ++v)
    if (tr.par[v] >= 0) sum[tr.par[v]] += sum[v];
  std::vector<i64> base(V);
  for (int v = 0; v < V; ++v) base[hld.to_seq(v)] = tr.cut[v] + sum[v];
  SegmentTree<monoid::AddMin<i64>> seg(base);

  std::vector<i64> ans(qs.size());
  for (std::size_t i = 0; i < qs.size(); ++i) {
    const int x = qs[i].first;
    const i64 d = qs[i].second - a[x];
    a[x] = qs[i].second;
    if (d) hld.path(x, tr.root, [&](int l, int r) {
      if (l > r) std::swap(l, r);
      seg.apply(l, r + 1, d);
    });
    ans[i] = seg.all_prod();
  }
  return ans;
}

}  // namespace mincut

#ifndef MINCUT_NO_MAIN
int main() {
  int n, m, q;
  must_scan(scanf("%d %d %d", &n, &m, &q), 3);
  std::vector<i64> a(n);
  for (auto &x : a) must_scan(scanf("%lld", &x), 1);
  std::vector<std::array<i64, 3>> es(m);
  for (auto &e : es) must_scan(scanf("%lld %lld %lld", &e[0], &e[1], &e[2]), 3);
  std::vector<std::pair<int, i64>> qs(q);
  for (auto &e : qs) must_scan(scanf("%d %lld", &e.first, &e.second), 2);
  print_all(mincut::solve(n, es, a, qs));
  return 0;
}
#endif
