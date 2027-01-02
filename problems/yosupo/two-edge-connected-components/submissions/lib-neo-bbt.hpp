#pragma once
// NeoLibrary の IncrementalBridgeBlockTree (neo/base/ds/graph/IncrementalBridgeBlockTree.hpp) を値なしの M = void で使う。
// 辺を 1 本ずつ足し、足したあとに leader(v) で二辺連結成分の代表を返す。
#include <optional>
#include "pj.hpp"
#include "neo/base/ds/graph/IncrementalBridgeBlockTree.hpp"
struct Solver {
 int n;
 const vector<array<int, 2>>& es;
 mutable optional<IncrementalBridgeBlockTree<>> bbt;  // leader() が経路を縮めるので mutable
 Solver(int n, const vector<array<int, 2>>& es): n(n), es(es) {}
 void run() {
  bbt.emplace(n);
  for(auto& e: es) bbt->add_edge(e[0], e[1]);
 }
 int comp(int v) const { return bbt->leader(v); }
};
