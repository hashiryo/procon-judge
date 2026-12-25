// lib.cpp を NeoLibrary で書いたもの。二重連結成分は biconnected_components で求め、頂点と成分を結ぶ block-cut tree を辺の列で
// 作って HeavyLightDecomposition に渡す。自己ループは連結性に効かないので捨てる。
#include <iostream>
#include <array>
#include <vector>
#include "neo/base/ds/tree/HeavyLightDecomposition.hpp"
#include "neo/algo/decide/graph/biconnected_components.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, M;
 in >> N >> M;
 vector<array<int, 2>> es;
 es.reserve(M);
 for(int i= 0, a, b; i < M; ++i) {
  in >> a >> b, --a, --b;
  if(a != b) es.push_back({a, b});
 }
 const auto bc= biconnected_components(N, es);
 vector<array<int, 2>> te;
 for(int k= 0; k < bc.count; ++k)
  for(int j= bc.start[k]; j < bc.start[k + 1]; ++j) te.push_back({N + k, bc.vertex[j]});
 HeavyLightDecomposition bct(N + bc.count, te, 0);
 int Q;
 in >> Q;
 while(Q--) {
  int x, y;
  in >> x >> y;
  if(x == y) out << 0 << '\n';
  else out << bct.dist(--x, --y) / 2 - 1 << '\n';
 }
 return 0;
}
