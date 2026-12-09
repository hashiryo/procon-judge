// lib.cpp の StronglyConnectedComponents を NeoLibrary のものにした。アルゴリズムは変えない。
// 今の Library の scc.dag(g) は成分の間の辺を sort と unique した DAG を返すので、同じ並びを作ってから
// 成分の番号の小さい順に流す (Neo の成分の番号も DAG のトポロジカル順)。
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>
#include "neo/algo/decide/graph/strongly_connected_components.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N, D, W;
 cin >> N >> D >> W;
 EdgeList g(N + N);
 for(int i= 0, a, b; i < D; ++i) cin >> a >> b, --a, --b, g.add_edge(a, b), g.add_edge(b, a);
 for(int i= 0, c, d; i < W; ++i) cin >> c >> d, c+= N - 1, d+= N - 1, g.add_edge(c, d), g.add_edge(d, c);
 for(int i= 0; i < N; ++i) g.add_edge(i, i + N);
 StronglyConnectedComponents scc= strongly_connected_components(2 * N, g.es);
 const int C= scc.count;
 vector<pair<int, int>> dag;
 for(auto [u, v]: g.es)
  if(int a= scc.comp[u], b= scc.comp[v]; a != b) dag.emplace_back(a, b);
 sort(dag.begin(), dag.end());
 dag.erase(unique(dag.begin(), dag.end()), dag.end());
 vector<long long> dp(C, 0);
 for(int i= 0; i < N; ++i) ++dp[scc.comp[i]];
 for(auto [a, b]: dag) dp[b]+= dp[a];
 long long ans= 0;
 for(int i= 0; i < N; ++i) ans+= dp[scc.comp[i + N]] - 1;
 cout << ans << '\n';
 return 0;
}
