// lib.cpp の block_cut_tree を NeoLibrary のものにした。木の頂点の並びは「元の頂点、塊」の同じ形で、
// 頂点 v の隣接の数が 1 より大きいかを見る所も変えない。
#include <iostream>
#include "neo/algo/decide/graph/block_cut_tree.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/base/core/graph/adjacency.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int V, E;
 cin >> V >> E;
 EdgeList g(V, E);
 for(int i= 0; i < E; ++i) cin >> g.es[i].u >> g.es[i].v;
 auto bct= block_cut_tree(V, g.es);
 auto adj= adjacency_vertex(bct.n, bct.es, Dir::both);
 for(int v= 0; v < V; ++v)
  if(adj[v].size() > 1) cout << v << '\n';
 return 0;
}
