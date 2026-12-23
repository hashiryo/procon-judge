// lib.cpp の Graph と minimum_spanning_aborescence を NeoLibrary のものにした。辺は EdgeList に読み、辺の並びと
// 辺の番号で引く重みの並びを minimum_spanning_arborescence に渡す。返る辺の番号から、各頂点の親を組む。
#include <array>
#include <numeric>
#include <vector>
#include "neo/algo/optimize/spanning/minimum_spanning_arborescence.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
using namespace std;
signed main() {
 ScannerSimd in;
 PrinterSimd out;
 int N, M, S;
 in >> N >> M >> S;
 vector<array<int, 3>> es(M);
 in >> es;
 EdgeList g(N, M);
 vector<long long> c(M);
 for(int i= 0; i < M; ++i) g.es[i]= {es[i][0], es[i][1]}, c[i]= es[i][2];
 const auto [X, used]= minimum_spanning_arborescence(N, g.es, c, S);
 vector<int> p(N);
 p[S]= S;
 for(int e: used) p[g.es[e].v]= g.es[e].u;
 out.print(X);
 out.print(p);
 return 0;
}
