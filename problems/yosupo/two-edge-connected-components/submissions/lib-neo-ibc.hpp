#pragma once
// NeoLibrary の IncrementalBridgeConnectivity (neo/base/ds/graph/IncrementalBridgeConnectivity.hpp)。
// 辺を 1 本ずつ足し、足したあとに leader(v) で二辺連結成分の代表を返す。
#include <optional>
#include "pj.hpp"
#include "neo/base/ds/graph/IncrementalBridgeConnectivity.hpp"
struct Solver {
 int n;
 const vector<array<int, 2>>& es;
 mutable optional<IncrementalBridgeConnectivity> ibc;  // leader() が経路を縮めるので mutable
 Solver(int n, const vector<array<int, 2>>& es): n(n), es(es) {}
 void run() {
  ibc.emplace(n);
  for(auto& e: es) ibc->add_edge(e[0], e[1]);
 }
 int comp(int v) const { return ibc->leader(v); }
};
