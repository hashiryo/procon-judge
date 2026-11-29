#pragma once
// yosupo-scc の隣接の引き方の比較 (3)。隣接を (行き先, 辺の番号) の CSR にして、DFS の 1 歩を 8 byte の読み込みで進める。
// 核は _shared/graph/scc_csr.hpp で、NeoLibrary の strongly_connected_components と同じ剥がしと path-based の DFS。
// SCC は辺の番号を使わないので、辺の番号を持つ分はそのまま重さになる (BipartiteMatching のように辺の番号が要る所と
// 同じ形で測るための版)。
#include "pj.hpp"
#include "_shared/graph/scc_csr.hpp"
inline graph::SccResult scc_csr_pair(const graph::Graph& g) {
 using namespace scc_csr_internal;
 return decompose<graph::OrientedEdge>(
     g, [&](int* start, graph::OrientedEdge* dat) {
      graph::build_csr<graph::Dir::forward, graph::OrientedEdge>(g.n, g.es, [](std::size_t i, int, int to) { return graph::OrientedEdge{to, int(i)}; }, start, dat);
     },
     [](const graph::OrientedEdge* dat, u32 k, u32) { return u32(dat[k].to); });
}
struct Solver {
 graph::Graph g;
 graph::SccResult r;
 Solver(int n, const vector<array<int, 2>>& es): g(n, es.size()) {
  for(size_t i= 0; i < es.size(); ++i) g.es[i]= {es[i][0], es[i][1]};
 }
 void run() { r= scc_csr_pair(g); }
 int count() const { return r.count; }
 int comp(int v) const { return r.comp[v]; }
};
