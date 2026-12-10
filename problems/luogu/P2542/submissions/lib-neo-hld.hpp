#pragma once
#include <algorithm>
#include <array>
#include <map>
#include <utility>
#include <vector>
#include "neo/algo/decide/graph/two_edge_connected_components.hpp"
#include "neo/base/core/algebra/monoid/Sum.hpp"
#include "neo/base/ds/range/segtree/AssignProd.hpp"
#include "neo/base/ds/tree/Tree.hpp"

// 最後のグラフ (削除されない辺だけ) の二辺連結成分に縮約して橋の木を作り、木の頂点に 1 を置く。
// 操作を逆順に見て、削除を辺の追加に読み替え、u-v の道の木の辺を 0 にする (その辺はもう橋でない)。
// クエリは道の和で、残っている橋の本数になる。区間代入 0 と区間和は AssignProd<Sum<int>> で持つ。
struct Solver {
  int n;
  explicit Solver(int n) : n(n) {}
  static std::pair<int, int> key(int u, int v) { return u < v ? std::pair{u, v} : std::pair{v, u}; }
  std::vector<int> solve(const std::vector<std::array<int, 2>> &edges,
                         const std::vector<std::array<int, 3>> &ops) {
    // 削除される本数を数え、最後のグラフの辺を残す。多重辺でも、同じ辺の組の削除の数だけ落とせばよい。
    std::map<std::pair<int, int>, int> del;
    for (const auto &o : ops)
      if (o[0] == 0) ++del[key(o[1], o[2])];
    std::vector<std::array<int, 2>> fin;
    fin.reserve(edges.size());
    for (const auto &e : edges) {
      auto it = del.find(key(e[0], e[1]));
      if (it != del.end() && it->second > 0) --it->second;
      else fin.push_back(e);
    }
    const auto cc = two_edge_connected_components(n, fin);
    std::vector<std::array<int, 2>> te;
    for (const auto &e : fin)
      if (cc.comp[e[0]] != cc.comp[e[1]]) te.push_back({cc.comp[e[0]], cc.comp[e[1]]});
    const Tree tr(cc.count, te, 0);
    std::vector<int> init(tr.size(), 1);
    SegmentTree<monoid::AssignProd<monoid::Sum<int>>> seg(init);
    std::vector<int> ans;
    for (int i = (int)ops.size() - 1; i >= 0; --i) {
      const int u = cc.comp[ops[i][1]], v = cc.comp[ops[i][2]];
      if (ops[i][0] == 0) {
        tr.path(u, v, [&](int l, int r) { seg.apply(std::min(l, r), std::max(l, r) + 1, 0); }, true);
      } else {
        int s = 0;
        tr.path(u, v, [&](int l, int r) { s += seg.prod(std::min(l, r), std::max(l, r) + 1); }, true);
        ans.push_back(s);
      }
    }
    std::reverse(ans.begin(), ans.end());
    return ans;
  }
};
