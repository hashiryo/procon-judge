// 今の Library の lib.cpp の算法 (全方位木 DP で各頂点の Grundy 値を求め、xor が 0 になる手を探す) を NeoLibrary の口に置き換えたもの。
#include <array>
#include <bitset>
#include <iostream>
#include <vector>
#include "neo/base/core/graph/adjacency.hpp"
#include "neo/base/engine/tree/Rerooting.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, M;
 in >> N >> M;
 vector<int> A(M);
 for(auto& a: A) in >> a, --a;
 vector<array<int, 2>> es(N - 1);
 for(auto& e: es) in >> e[0] >> e[1], --e[0], --e[1];

 // 状態 (今いる頂点, 直前にいた頂点) の Grundy 値は、寄与を値の bit の OR でまとめて mex を取れば求まる。
 using U= bitset<1024>;
 auto put_edge= [](int, int, int g_child) -> U {
  U b;
  b.set(g_child);
  return b;
 };
 auto op= [](const U& l, const U& r) -> U { return l | r; };
 auto put_vertex= [](int, const U& s) -> int {
  for(int i= 0;; ++i)
   if(!s.test(i)) return i;
 };
 Rerooting<int> rr(N, es, put_edge, op, U{}, put_vertex);

 int S= 0;
 for(int a: A) S^= rr[a];

 auto adjv= adjacency_vertex(N, es, Dir::both);
 // 勝つ手があるかは、ねこの番号ではなく、今いる頂点だけで決まる。同じ頂点のねこは 1 回だけ調べればよい。
 // 今の lib.cpp は同じ頂点のねこごとに隣を走査するので、次数の大きい頂点にねこが多いと遅い。
 vector<char> tried(N, 0);
 for(int k= 0; k < M; ++k) {
  int u= A[k];
  if(tried[u]) continue;
  tried[u]= 1;
  for(int w: adjv[u])
   if((S ^ rr[u] ^ rr(u, w)) == 0) {
    out << (k + 1) << ' ' << (w + 1) << '\n';
    return 0;
   }
 }
 out << -1 << ' ' << -1 << '\n';
 return 0;
}
