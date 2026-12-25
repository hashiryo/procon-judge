// NeoLibrary の PrimalDual (neo/algo/optimize/flow/PrimalDual.hpp) で、頂点 1 から n へ流せるだけ流す。
#include <iostream>
#include "neo/algo/optimize/flow/PrimalDual.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n, m;
 in >> n >> m;
 PrimalDual<long long, long long> g(n);
 while(m--) {
  int s, t;
  long long c, w;
  in >> s >> t >> c >> w;
  g.add_edge(s - 1, t - 1, c, w);
 }
 const auto [f, c]= g.flow(0, n - 1);
 out << f << ' ' << c << '\n';
}
