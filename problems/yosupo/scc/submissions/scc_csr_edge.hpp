#pragma once
// yosupo-scc の隣接の引き方の比較 (2)。隣接を土台の辺の番号の CSR にして、DFS の 1 歩を行き先 g.es[e].to(v) で進める。
// 核は _shared/graph/scc_csr.hpp で、NeoLibrary の strongly_connected_components と同じ剥がしと path-based の DFS。
// 頂点の CSR の版と違い、行き先を引くのに辺の列をもう 1 回読む。
#include "pj.hpp"
#include "_shared/graph/scc_csr.hpp"
inline graph::SccResult scc_csr_edge(const graph::Graph& g) {
 using namespace scc_csr_internal;
 return decompose<unsigned>(
     g, [&](int* start, unsigned* dat) { graph::build_csr<graph::Dir::forward, unsigned>(g.n, g.es, [](std::size_t i, int, int) { return unsigned(i); }, start, dat); },
     [&](const unsigned* dat, u32 k, u32 v) { return u32(g.es[dat[k]].to(int(v))); });
}
struct Solver {
 graph::Graph g;
 graph::SccResult r;
 Solver(int n, const vector<array<int, 2>>& es): g(n, es.size()) {
  for(size_t i= 0; i < es.size(); ++i) g.es[i]= {es[i][0], es[i][1]};
 }
 void run() { r= scc_csr_edge(g); }
 int count() const { return r.count; }
 int comp(int v) const { return r.comp[v]; }
};
