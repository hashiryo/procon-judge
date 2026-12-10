#pragma once
#include <queue>
#include <utility>
#include "common.hpp"
#include "neo/base/ds/graph/IncrementalBridgeBlockTree.hpp"

// 新しい IncrementalBridgeBlockTree をそのまま使う。構築で全辺を add_edge し、二辺連結成分の代表を
// leader で引く。道の上の最大は prod で取り、獲物の出し入れはブロックの値 (成分の先頭の獲物) を
// set_block で書き換える。成分ごとの優先度付きキューは、街の番号で引く (代表は街の番号のどれか)。
struct Solver {
  IncrementalBridgeBlockTree<MaxPrey> st;
  vector<priority_queue<i64>> pq;

  Solver(int n, const vector<array<int, 2>> &edges) : st(n), pq(n) {
    for (auto &e : edges) st.add_edge(e[0], e[1]);
    for (int v = 0; v < n; ++v) {
      const int c = st.leader(v);
      st.set_block(c, {-1, c});
    }
  }

  void add(int u, i64 w) {
    const int c = st.leader(u);
    pq[c].push(w);
    st.set_block(c, {pq[c].top(), c});
  }

  i64 take(int s, int t) {
    auto [w, c] = st.prod(s, t);
    if (w == -1) return -1;
    pq[c].pop();
    st.set_block(c, {pq[c].empty() ? -1 : pq[c].top(), c});
    return w;
  }
};
