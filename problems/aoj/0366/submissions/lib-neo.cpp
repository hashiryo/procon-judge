// lib.cpp の StronglyConnectedComponents を NeoLibrary のものにした。アルゴリズムは変えない。
// 今の Library の scc.dag(g) は成分の間の辺を重複を除いた DAG を返すが、ここで要るのは成分ごとの
// 出る辺と入る辺の有無だけなので、辺を 1 回なめて直接立てる。
#include <algorithm>
#include <iostream>
#include <vector>
#include "neo/algo/decide/graph/strongly_connected_components.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N, M;
 cin >> N >> M;
 EdgeList g(N, M);
 for(int i= 0; i < M; ++i) cin >> g.es[i].u >> g.es[i].v;
 StronglyConnectedComponents scc= strongly_connected_components(N, g.es);
 const int C= scc.count;
 if(C == 1) return cout << 0 << '\n', 0;
 vector<char> has_in(C, 0), has_out(C, 0);
 for(auto [u, v]: g.es)
  if(int a= scc.comp[u], b= scc.comp[v]; a != b) has_out[a]= 1, has_in[b]= 1;
 int src= 0, snk= 0;
 for(int i= 0; i < C; ++i) src+= !has_in[i], snk+= !has_out[i];
 cout << max(src, snk) << '\n';
 return 0;
}
