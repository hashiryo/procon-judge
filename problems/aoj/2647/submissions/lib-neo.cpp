// lib.cpp の minimum_spanning_aborescence を NeoLibrary の minimum_spanning_arborescence にした。
// 口は (頂点の数, 辺の並び, 辺の番号で引く重み, 根) で、返すのは {総和, 選んだ辺の番号} と同じ。
#include <algorithm>
#include <iostream>
#include <vector>
#include "neo/algo/optimize/spanning/minimum_spanning_arborescence.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N, M;
 cin >> N >> M;
 EdgeList g(N);
 vector<int> c, able(N, true);
 for(int i= 0; i < M; i++) {
  int a, b;
  cin >> a >> b;
  able[b]= false;
  g.add_edge(a, b), c.push_back(0);
  g.add_edge(b, a), c.push_back(1);
 }
 int best= 1 << 30;
 vector<int> capitals;
 for(int i= 0; i < N; i++)
  if(able[i]) {
   auto [cost, chosen]= minimum_spanning_arborescence(N, g.es, c, i);
   if(best > cost) best= cost, capitals= {i};
   else if(cost == best) capitals.push_back(i);
  }
 int n= capitals.size();
 cout << n << " " << best << '\n';
 for(int i= 0; i < n; ++i) cout << capitals[i] << " \n"[i == n - 1];
 return 0;
}
