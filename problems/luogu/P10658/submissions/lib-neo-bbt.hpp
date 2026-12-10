#pragma once
#include <vector>
#include "neo/base/ds/graph/IncrementalBridgeBlockTree.hpp"

// 新しい IncrementalBridgeBlockTree をそのまま使う。地点の値は群 (和と逆元) で持ち、add_edge が
// 道を縮めるたびにブロックの値 (成分内の台数の和) を畳む。クエリは道の上のブロックの値の和。
struct SumGroup {
  using T = long long;
  using commute = void;
  static T ti() { return 0; }
  static T op(T a, T b) { return a + b; }
  static T inv(T a) { return -a; }
};

struct Solver {
  IncrementalBridgeBlockTree<SumGroup> st;

  Solver(int n, const std::vector<long long> &a) : st(n) {
    for (int i = 0; i < n; ++i) st.set_vertex(i, a[i]);
  }
  void link(int a, int b) { st.add_edge(a, b); }
  void set_value(int a, long long b) { st.set_vertex(a, b); }
  long long query(int a, int b) {
    if (!st.connected(a, b)) return -1;
    return st.prod(a, b);
  }
};
