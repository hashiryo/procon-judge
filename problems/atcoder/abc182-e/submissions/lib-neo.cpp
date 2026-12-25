#include <iostream>
#include "neo/base/ds/set/RangeSet.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int H, W, N, M;
 in >> H >> W >> N >> M;
 int A[N], B[N], C[M], D[M];
 for(int i= 0; i < N; ++i) in >> A[i] >> B[i], --A[i], --B[i];
 for(int i= 0; i < M; ++i) in >> C[i] >> D[i], --C[i], --D[i];
 bool g[H][W];
 for(int i= H; i--;) fill_n(g[i], W, 0);
 {
  RangeSet<int> rs[H], res[H];
  for(int i= H; i--;) rs[i].insert(0, W - 1);
  for(int i= M; i--;) rs[C[i]].erase(D[i], D[i]);
  for(int i= N; i--;) res[A[i]].insert(rs[A[i]].covered_by(B[i]));
  for(int i= H; i--;)
   for(int j= W; j--;) g[i][j]|= res[i].covered_by(j);
 }
 {
  RangeSet<int> rs[W], res[W];
  for(int i= W; i--;) rs[i].insert(0, H - 1);
  for(int i= M; i--;) rs[D[i]].erase(C[i], C[i]);
  for(int i= N; i--;) res[B[i]].insert(rs[B[i]].covered_by(A[i]));
  for(int j= W; j--;)
   for(int i= H; i--;) g[i][j]|= res[j].covered_by(i);
 }
 int ans= 0;
 for(int i= H; i--;)
  for(int j= W; j--;) ans+= g[i][j];
 out << ans << '\n';
 return 0;
}
