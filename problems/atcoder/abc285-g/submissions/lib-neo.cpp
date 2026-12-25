// NeoLibrary の MaxFlowLowerBound (neo/algo/optimize/flow/MaxFlowLowerBound.hpp) で解く。マスを (i + j) の偶奇で
// 黒と白に分け、s から黒のマスへ、白のマスから t へ、2 のマスは下限 1、? のマスは下限 0 で上限 1 の辺を張り、1 でない
// 隣り合う黒から白へ上限 1 の辺を張る。2 のマスを全部覆うマッチングは、この網で s から t へ流す流れと同じなので、
// max_flow が値を返すかで判定する。
#include <iostream>
#include <string>
#include <vector>
#include "neo/algo/optimize/flow/MaxFlowLowerBound.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int h, w;
 in >> h >> w;
 vector<string> c(h);
 for(auto& row: c) in >> row;
 const int s= h * w, t= s + 1;
 MaxFlowLowerBound<long long> g(h * w + 2);
 for(int i= 0; i < h; ++i)
  for(int j= 0; j < w; ++j) {
   if(c[i][j] == '1') continue;
   const int v= i * w + j, lo= c[i][j] == '2';
   if((i + j) % 2) {
    g.add_edge(v, t, lo, 1);
    continue;
   }
   g.add_edge(s, v, lo, 1);
   if(i > 0 && c[i - 1][j] != '1') g.add_edge(v, v - w, 0, 1);
   if(i + 1 < h && c[i + 1][j] != '1') g.add_edge(v, v + w, 0, 1);
   if(j > 0 && c[i][j - 1] != '1') g.add_edge(v, v - 1, 0, 1);
   if(j + 1 < w && c[i][j + 1] != '1') g.add_edge(v, v + 1, 0, 1);
  }
 out << (g.max_flow(s, t) ? "Yes" : "No") << '\n';
}
