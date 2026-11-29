#pragma once
// NeoLibrary の strongly_connected_components を、土台の辺の列の型 (problems/_shared/graph/) を受ける形に写した版
// (_shared/graph/scc.hpp)。中で組む隣接 (頂点ごとの連結リスト) と剥がしと path-based の DFS は NeoLibrary と同じで、
// 変えたのは入力の受け方だけ。辺は Solver を組むときに Graph へ写す (計測区間の外)。
#include "pj.hpp"
#include "_shared/graph/scc.hpp"
struct Solver {
 graph::Graph g;
 graph::SccResult r;
 Solver(int n, const vector<array<int, 2>>& es): g(n, es.size()) {
  for(size_t i= 0; i < es.size(); ++i) g.es[i]= {es[i][0], es[i][1]};
 }
 void run() { r= graph_strongly_connected_components(g); }
 int count() const { return r.count; }
 int comp(int v) const { return r.comp[v]; }
};
