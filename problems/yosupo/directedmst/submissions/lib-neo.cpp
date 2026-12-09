// lib.cpp の Graph と minimum_spanning_aborescence を NeoLibrary のものにした。辺は EdgeList に読み、辺の並びと
// 辺の番号で引く重みの並びを minimum_spanning_arborescence に渡す。返る辺の番号から、各頂点の親を組む。
#include <iostream>
#include <numeric>
#include <vector>
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/algo/optimize/spanning/minimum_spanning_arborescence.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N, M, S;
 cin >> N >> M >> S;
 EdgeList g(N, M);
 vector<long long> c(M);
 for(int i= 0; i < M; ++i) cin >> g.es[i].u >> g.es[i].v >> c[i];
 auto [X, es]= minimum_spanning_arborescence(N, g.es, c, S);
 vector<int> p(N);
 p[S]= S;
 for(auto e: es) p[g.es[e].v]= g.es[e].u;
 cout << X << '\n';
 for(int i= 0; i < N; ++i) cout << p[i] << " \n"[i + 1 == N];
 return 0;
}
