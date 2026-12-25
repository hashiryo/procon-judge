// lib.cpp の block_cut_tree と HeavyLightDecomposition を NeoLibrary のものにした。アルゴリズムは変えない。
// 二重連結成分の塊の番号の付け方が今の Library と違うが、元の頂点どうしの道の長さは変わらない。
#include <iostream>
#include "neo/algo/decide/graph/block_cut_tree.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/base/ds/tree/HeavyLightDecomposition.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n, m, q;
 in >> n >> m >> q;
 EdgeList g(n, m);
 for(int i= 0; i < m; ++i) {
  int u, v;
  in >> u >> v;
  g.es[i]= {--u, --v};
 }
 auto bct= block_cut_tree(n, g.es);
 HeavyLightDecomposition hld(bct.n, bct.es);
 while(q--) {
  int u, v, w;
  in >> u >> v >> w;
  --u, --v, --w;
  if(!hld.connected(u, w) || !hld.connected(w, v)) out << "NO";
  else {
   int tmp= hld.dist(u, w) + hld.dist(w, v) - hld.dist(u, v);
   out << (tmp == 0 || tmp == 2 ? "YES" : "NO");
  }
  if(q) out << '\n';
 }
 return 0;
}
