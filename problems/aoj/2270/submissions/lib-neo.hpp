#pragma once
#include <algorithm>
#include <array>
#include "pj.hpp"
#include "neo/base/ds/range/PersistentSegmentTree.hpp"
#include "neo/base/ds/tree/HeavyLightDecomposition.hpp"

// common.hpp の PathSolver と同じ解き方を、木を NeoLibrary の HeavyLightDecomposition、根からの値の個数を NeoLibrary の
// 永続セグメント木 (neo/base/ds/range/PersistentSegmentTree.hpp) にして書いたもの。根から順に版を作るところは、再帰の
// DFS をやめて HLD の位置の順 (親が子より前) に回す。4 本の版を同時に降りる max_right で、道の上の k 番目を 1 回の降下で
// 引く (check は版 v + 版 w - 版 lca - 版 parent(lca) の先頭 r 個の個数が k 未満)。common.hpp は今の Library の HLD を
// 読むので、名前がぶつからないようここでは読まない。
struct Solver {
  struct CountSum {
    using T = int;
    static T ti() { return 0; }
    static T op(T l, T r) { return l + r; }
  };
  using Seg = PersistentSegmentTree<CountSum>;
  int n;
  vector<i64> x;
  vector<array<int, 2>> edges;
  vector<array<int, 3>> qs;
  vector<i64> ans;
  Solver(int n, const vector<i64> &x, const vector<array<int, 2>> &edges, const vector<array<int, 3>> &qs)
      : n(n), x(x), edges(edges), qs(qs) {}
  void run() {
    vector<array<int, 2>> es(edges);
    es.push_back({0, 1});  // 仮の根 0 を頂点 1 の親にする
    HeavyLightDecomposition tree(n + 1, es, 0);
    // 値は座標圧縮する (問いの答えは xs から引く)。
    vector<i64> xs(x.begin() + 1, x.end());
    sort(xs.begin(), xs.end()), xs.erase(unique(xs.begin(), xs.end()), xs.end());
    const int m = (int)xs.size();
    auto idx = [&](i64 v) { return int(lower_bound(xs.begin(), xs.end(), v) - xs.begin()); };
    vector<Seg> segs(n + 1);
    segs[0] = Seg(m);
    for (int i = 1; i <= n; ++i) {
      const int v = tree.to_vertex(i), p = tree.parent(v), k = idx(x[v]);
      segs[v] = segs[p].set(k, segs[p].get(k) + 1);
    }
    ans.clear();
    ans.reserve(qs.size());
    for (auto &e : qs) {
      const int v = e[0], w = e[1], k = e[2];
      const int lca = tree.lca(v, w), lcap = tree.parent(lca);
      // segs[v] + segs[w] - segs[lca] - segs[parent(lca)] が道の上の個数。値の小さい方から数えて k 番目 (1 始まり) の
      // 値は、先頭 r 個の個数が k 未満でいる最大の r の位置にある。
      const std::array<Seg, 4> vs{segs[v], segs[w], segs[lca], segs[lcap]};
      const int pos = Seg::max_right(vs, 0, [k](std::array<int, 4> c) { return c[0] + c[1] - c[2] - c[3] < k; });
      ans.push_back(xs[pos]);
    }
  }
  const vector<i64> &answer() const { return ans; }
};
