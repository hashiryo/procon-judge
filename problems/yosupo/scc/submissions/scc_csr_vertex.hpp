#pragma once
// yosupo-scc の隣接の引き方の比較 (1)。隣接を土台の頂点の CSR (行き先の頂点の列) にして、DFS の 1 歩を CSR の位置の
// 読み込みで進める。核は _shared/graph/scc_csr.hpp で、NeoLibrary の strongly_connected_components と同じ剥がしと
// path-based の DFS。NeoLibrary の版との違いは、隣接が連結リストではなく CSR になったことだけ。
#include "pj.hpp"
#include "_shared/graph/scc_csr.hpp"
inline graph::SccResult scc_csr_vertex(const graph::Graph& g) {
 using namespace scc_csr_internal;
 return decompose<unsigned>(
     g, [&](int* start, unsigned* dat) { graph::build_csr<graph::Dir::forward, unsigned>(g.n, g.es, [](std::size_t, int, int to) { return unsigned(to); }, start, dat); },
     [](const unsigned* dat, u32 k, u32) { return dat[k]; });
}
struct Solver {
 graph::Graph g;
 graph::SccResult r;
 Solver(int n, const vector<array<int, 2>>& es): g(n, es.size()) {
  for(size_t i= 0; i < es.size(); ++i) g.es[i]= {es[i][0], es[i][1]};
 }
 void run() { r= scc_csr_vertex(g); }
 int count() const { return r.count; }
 int comp(int v) const { return r.comp[v]; }
};
