// NeoLibrary の 1/3 重心分解 (CentroidDecomposition3) を使う。パス u-v は、色の違う 2 頂点を結ぶ組として
// ちょうど 1 つのノードに受け持たれる。そのノードでは、パスは u から重心へ上る道と、重心から v へ下る道になる。
// 操作をノードごとにまとめ、端点の (時刻, 値) を置いて、重心からの部分木の最大の時刻を下から配る。
// 各頂点は複数のノードに現れるので、そのうちで一番新しい時刻の値を採る。時刻の比較だけで引き算は使わない。
#pragma once
#include <algorithm>
#include <array>
#include <span>
#include <vector>
#include "neo/base/ds/tree/CentroidDecomposition3.hpp"

struct Solver {
  struct Op {
    int node, u, v, x, t;
  };
  int n, tick = 0;
  std::vector<int> init, best_t, best_v;
  CentroidDecomposition3 cd;
  std::vector<Op> ops;

  explicit Solver(int n_, const std::vector<std::array<int, 2>> &es, const std::vector<int> &init_)
      : n(n_), init(init_), best_t(n_, -1), best_v(n_, 0), cd(n_, es) {}

  void assign_path(int u, int v, int x) {
    const int t = tick++;
    if (u == v) {
      best_t[u] = t, best_v[u] = x;
      return;
    }
    ops.push_back({cd.split(u, v).node, u, v, x, t});
  }

  std::vector<int> answer() {
    const int k = cd.node_count(), m = int(ops.size());
    // ノードごとに操作をまとめる (安定な数え上げのソート。ノードの中では時刻の順に並ぶ)。
    std::vector<int> start(k + 1, 0), order(m);
    for (const auto &op : ops) ++start[op.node + 1];
    for (int x = 0; x < k; ++x) start[x + 1] += start[x];
    {
      std::vector<int> cur(start.begin(), start.begin() + k);
      for (int i = 0; i < m; ++i) order[cur[ops[i].node]++] = i;
    }
    int maxs = 0;
    for (int x = 0; x < k; ++x) maxs = std::max(maxs, cd.node_size(x));
    std::vector<int> mt(maxs), mv(maxs), ownt(n, -1), ownv(n, 0);
    for (int x = 0; x < k; ++x) {
      const auto vs = cd.vertices(x);
      const int s = int(vs.size());
      for (int j = start[x]; j < start[x + 1]; ++j) {
        const Op &op = ops[order[j]];
        if (op.t > ownt[op.u]) ownt[op.u] = op.t, ownv[op.u] = op.x;
        if (op.t > ownt[op.v]) ownt[op.v] = op.t, ownv[op.v] = op.x;
      }
      for (int i = 0; i < s; ++i) mt[i] = ownt[vs[i]], mv[i] = ownv[vs[i]];
      // 部分木の最大の時刻を下から配る。位置 0 が重心で、その部分木は成分の全部。
      for (int i = s - 1; i > 0; --i) {
        const int p = cd.parent_pos(x, i);
        if (mt[i] > mt[p]) mt[p] = mt[i], mv[p] = mv[i];
      }
      for (int i = 0; i < s; ++i) {
        const int w = vs[i];
        if (mt[i] > best_t[w]) best_t[w] = mt[i], best_v[w] = mv[i];
        ownt[w] = -1, ownv[w] = 0;
      }
    }
    std::vector<int> res(n);
    for (int w = 0; w < n; ++w) res[w] = best_t[w] < 0 ? init[w] : best_v[w];
    return res;
  }
};
