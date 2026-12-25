#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/algo/count/graph/graph.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
using Z= ZMod<998244353>;
signed main() {
 int n, m;
 in >> n >> m;
 sps::Edges es;
 for(int i= 0, u, v; i < m; ++i) in >> u >> v, es.push_back({u - 1, v - 1});
 auto x= sps::graph<Z>(n, es);
 auto y= sps::connected_graph<Z>(n, es);
 int all= (1 << n) - 1;
 for(int k= 1; k < n; ++k) {
  Z ans= 0;
  for(int s= 1; s <= all; s+= 2)
   if((s >> k) & 1) ans+= y[s] * x[all ^ s];
  out << ans << '\n';
 }
 return 0;
}
