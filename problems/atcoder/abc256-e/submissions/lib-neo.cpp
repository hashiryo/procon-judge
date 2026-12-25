// lib.cpp の StronglyConnectedComponents を NeoLibrary のものにした。アルゴリズムは変えない。
// 今の Library の scc.block(i) は成分 i の頂点の並びを返すが、ここで要るのは成分ごとの最小の C と、
// 頂点が 2 つ以上あるかだけなので、頂点を 1 回なめて数える。
#include <algorithm>
#include <iostream>
#include <vector>
#include "neo/algo/decide/graph/strongly_connected_components.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 EdgeList g(N, N);
 for(int i= 0, X; i < N; ++i) in >> X, g.es[i]= {i, --X};
 vector<int> C(N);
 for(int i= 0; i < N; ++i) in >> C[i];
 StronglyConnectedComponents scc= strongly_connected_components(N, g.es);
 const int K= scc.count;
 vector<int> sz(K, 0), mn(K, 1 << 30);
 for(int v= 0; v < N; ++v) ++sz[scc.comp[v]], mn[scc.comp[v]]= min(mn[scc.comp[v]], C[v]);
 long long ans= 0;
 for(int i= 0; i < K; ++i)
  if(sz[i] > 1) ans+= mn[i];
 out << ans << '\n';
 return 0;
}
