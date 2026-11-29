#pragma once
#include <vector>
#include "_shared/graph/graph.hpp"
// NeoLibrary の bipartite_coloring を、土台の辺の列の型 (graph::Graph) を受ける形に写したもの。中で組む隣接は今のまま
// (数え上げのソートの CSR を vector で組む) で、変えたのは入力の受け方だけ。辺は g.es から読む。
inline std::vector<int> graph_bipartite_coloring(const graph::Graph& g) {
 const int n= g.n;
 std::vector<int> st(n + 1), to(2 * g.es.size()), col(n, -1), q(n);
 for(auto& e: g.es) {
  const int u= e.u, v= e.v;
  if(u == v) return {};
  ++st[u + 1], ++st[v + 1];
 }
 for(int i= 0; i < n; ++i) st[i + 1]+= st[i];
 {
  std::vector<int> p(st.begin(), st.end() - 1);
  for(auto& e: g.es) {
   const int u= e.u, v= e.v;
   to[p[u]++]= v, to[p[v]++]= u;
  }
 }
 for(int s= 0; s < n; ++s)
  if(col[s] < 0) {
   int h= 0, t= 0;
   col[s]= 0, q[t++]= s;
   while(h < t) {
    const int u= q[h++];
    for(int k= st[u]; k < st[u + 1]; ++k)
     if(const int w= to[k]; col[w] < 0) col[w]= col[u] ^ 1, q[t++]= w;
     else if(col[w] == col[u]) return {};
   }
  }
 return col;
}
