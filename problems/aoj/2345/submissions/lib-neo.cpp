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
 out.fixed(12);
 int N, M, P;
 in >> N >> M >> P;
 sps::Edges es;
 for(int i= 0, u, v; i < M; i++) in >> u >> v, es.push_back({u - 1, v - 1});
 if(P == 0) return out << (sps::connected_component_num(N, es).back() == 1) << '\n', 0;
 auto e= sps::edge_num(N, es);
 vector<double> h(e.size());
 for(int s= e.size(); s--;) h[s]= pow(100. / P, e[s]);
 auto f= sps::log(h);
 out << f.back() * pow(double(P) / 100, e.back()) << '\n';
 return 0;
}
