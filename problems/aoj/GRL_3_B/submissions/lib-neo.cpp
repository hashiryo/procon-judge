// lib.cpp の IncrementalBridgeConnectivity を NeoLibrary のものにした。口は同じ (add_edge、two_edge_connected)。
// 橋の並びは minmax でそろえて sort する。
#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/base/ds/graph/IncrementalBridgeConnectivity.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int V, E;
 in >> V >> E;
 EdgeList g(V, E);
 for(int i= 0; i < E; ++i) in >> g.es[i].u >> g.es[i].v;
 IncrementalBridgeConnectivity ibc(V);
 for(auto [u, v]: g.es) ibc.add_edge(u, v);
 vector<pair<int, int>> ans;
 for(auto [u, v]: g.es)
  if(!ibc.two_edge_connected(u, v)) ans.emplace_back(min(u, v), max(u, v));
 sort(ans.begin(), ans.end());
 for(auto [a, b]: ans) out << a << " " << b << '\n';
 return 0;
}
