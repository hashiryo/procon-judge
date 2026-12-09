// Library Checker の graph/global_minimum_cut_of_dynamic_star_augmented_graph を NeoLibrary の部品で解く。
// 方式: Nagamochi–Ibaraki の最小次数順で EVS 木 (極小集合の木) を作り、星の辺の重みの変更を static top tree で捌く。
// EVS 木の節 S について、H の S のカットは cut_G(S) + (S の頂点の星の重みの和) になる。H の最小カットは
// この最小 (根は 0 + 全部の和 = 頂点 N だけのカット) なので、木の各節の値 cut + 部分木の星の重みの和の最小を
// 持てばよい。星の重み a_x を y に変えると、x の先祖の節の値だけが y - a_x だけ変わる。
#include "pj.hpp"

#include <algorithm>
#include <array>
#include <limits>
#include <numeric>
#include <utility>
#include <vector>

#include "neo/base/core/graph/adjacency.hpp"
#include "neo/base/ds/set/DaryHeap.hpp"
#include "neo/base/ds/set/UnionFind.hpp"
#include "neo/base/engine/tree/StaticTopTree.hpp"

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
// EVS 木の節の値は cut + 部分木の星の重みの和で、最小カットはこの最小。道のクラスタは、道の和 s、
// 道の中の値の最小 pm、道にぶら下がる軽い部分木の値の最小 sm を持つ。
std::vector<i64> solve(int n, const std::vector<std::array<i64, 3>> &es, std::vector<i64> a,
                       const std::vector<std::pair<int, i64>> &qs) {
  const EvsTree tr = build_evs(n, es);
  const int V = int(tr.par.size());
  const i64 INF = std::numeric_limits<i64>::max() / 4;
  struct Path {
    i64 s, pm, sm;  // 和、道の中の (cut + 部分木の和) の最小、軽い部分木の最小
  };
  struct Point {
    i64 s, m;  // 軽い部分木の和と最小
  };
  auto weight = [&](int v) -> i64 { return v < n ? a[v] : 0; };
  auto vertex = [&](int v) -> Path { return Path{weight(v), tr.cut[v] + weight(v), INF}; };
  auto add_vertex = [&](const Point &p, int v) -> Path {
    return Path{p.s + weight(v), tr.cut[v] + p.s + weight(v), p.m};
  };
  auto compress = [](const Path &up, const Path &down) -> Path {
    return Path{up.s + down.s, std::min(up.pm + down.s, down.pm), std::min(up.sm, down.sm)};
  };
  auto rake = [](const Point &l, const Point &r) -> Point { return Point{l.s + r.s, std::min(l.m, r.m)}; };
  auto add_edge = [](const Path &p, int) -> Point { return Point{p.s, std::min(p.pm, p.sm)}; };
  // EVS 木の辺 (子 → 親)。
  std::vector<std::array<int, 2>> edges;
  edges.reserve(V > 0 ? V - 1 : 0);
  for (int v = 0; v < V; ++v)
    if (tr.par[v] >= 0) edges.push_back({v, tr.par[v]});
  auto stt = make_static_top_tree<Path, Point>(V, edges, tr.root, vertex, compress, rake, add_edge, add_vertex,
                                               Point{0, INF});

  std::vector<i64> ans(qs.size());
  for (std::size_t i = 0; i < qs.size(); ++i) {
    const int x = qs[i].first;
    a[x] = qs[i].second;
    stt.update(x);
    ans[i] = std::min(stt.root().pm, stt.root().sm);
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
