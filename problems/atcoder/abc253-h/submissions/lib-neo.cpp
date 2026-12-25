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
 auto tree= sps::tree<Z>(n, es);
 auto f= sps::egf_transposed(tree);
 Z fact= 1, iv= Z(1) / m, pw= 1;
 for(int i= 1; i < n; i++) out << f[n - i] * (fact*= i) * (pw*= iv) << '\n';
 return 0;
}
