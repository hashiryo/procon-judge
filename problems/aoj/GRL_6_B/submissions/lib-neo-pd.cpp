// NeoLibrary の PrimalDual (neo/algo/optimize/flow/PrimalDual.hpp) で、頂点 0 から V - 1 へ F まで流す。F 流せなければ -1。
#include <iostream>
#include "neo/algo/optimize/flow/PrimalDual.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int V, E, F;
 in >> V >> E >> F;
 PrimalDual<int, long long> g(V);
 while(E--) {
  int u, v, c, d;
  in >> u >> v >> c >> d;
  g.add_edge(u, v, c, d);
 }
 const auto [f, c]= g.flow(0, V - 1, F);
 out << (f == F ? c : -1) << '\n';
}
