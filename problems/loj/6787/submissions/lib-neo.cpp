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
 int n;
 in >> n;
 sps::Edges es;
 for(int i= 0; i < n; ++i)
  for(int j= 0; j < n; ++j) {
   bool c;
   in >> c;
   if(c && i < j) es.push_back({i, j});
  }
 auto f= sps::chromatic_polynomial<Z>(n, es);
 for(int i= 0; i <= n; ++i) out << f[i] << " \n"[i == n];
 return 0;
}
