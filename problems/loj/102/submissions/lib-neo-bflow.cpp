// NeoLibrary の b-flow の型 MinCostFlow (neo/algo/optimize/flow/MinCostFlow.hpp、cost scaling) の flow(s, t) で、頂点 1 から n へ
// 流せるだけ流す (最小費用最大流)。
#include <iostream>
#include "neo/algo/optimize/flow/MinCostFlow.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n, m;
 in >> n >> m;
 MinCostFlow<long long, long long> g(n);
 while(m--) {
  int s, t;
  long long c, w;
  in >> s >> t >> c >> w;
  g.add_edge(s - 1, t - 1, c, w);
 }
 const long long f= g.flow(0, n - 1);
 out << f << ' ' << (long long)g.cost() << '\n';
}
