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
 out << sps::acyclic_orientations<Z>(n, es).back() * m / 2 << '\n';
 return 0;
}
