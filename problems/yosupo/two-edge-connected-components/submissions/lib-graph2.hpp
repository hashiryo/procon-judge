#pragma once
// 2 回目の土台の二辺連結成分分解 (problems/_shared/graph/two_edge_connected_components2.hpp)。辺の並びをテンプレートで受け、
// 写さない。中身 (次数 1 以下の剥がしと、2-core の CSR と、path-based の DFS) は NeoLibrary の two_edge_connected_components と
// 同じ。
#include "pj.hpp"
#include "_shared/graph/two_edge_connected_components2.hpp"
struct Solver {
 int n;
 const vector<array<int, 2>>& es;
 graph2::TwoEdgeConnectedComponents r;
 Solver(int n, const vector<array<int, 2>>& es): n(n), es(es) {}
 void run() { r= graph2::two_edge_connected_components(n, es); }
 int comp(int v) const { return r.comp[v]; }
};
