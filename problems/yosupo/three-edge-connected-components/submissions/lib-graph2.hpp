#pragma once
// 2 回目の土台の三辺連結成分分解 (problems/_shared/graph/three_edge_connected_components2.hpp)。辺の並びをテンプレートで受け、
// 写さない。中身 (次数 1 以下の剥がしと、2-core の CSR と、Tsin の吸収の形の DFS) は NeoLibrary の
// three_edge_connected_components と同じ。
#include "pj.hpp"
#include "_shared/graph/three_edge_connected_components2.hpp"
struct Solver {
 int n;
 const vector<array<int, 2>>& es;
 graph2::ThreeEdgeConnectedComponents r;
 Solver(int n, const vector<array<int, 2>>& es): n(n), es(es) {}
 void run() { r= graph2::three_edge_connected_components(n, es); }
 int comp(int v) const { return r.comp[v]; }
};
