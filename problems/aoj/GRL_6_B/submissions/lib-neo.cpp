// NeoLibrary の MinCostFlow (neo/algo/optimize/flow/MinCostFlow.hpp) で、頂点 0 から V - 1 へ F 流す b-flow として解く。
#include <iostream>
#include "neo/algo/optimize/flow/MinCostFlow.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int V, E, F;
 in >> V >> E >> F;
 MinCostFlow<long long, long long> g(V);
 while(E--) {
  int u, v, c, d;
  in >> u >> v >> c >> d;
  g.add_edge(u, v, c, d);
 }
 g.add_supply(0, F), g.add_supply(V - 1, -F);
 out << (g.solve() ? (long long)g.cost() : -1) << '\n';
}
