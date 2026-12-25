// NeoLibrary の負の閉路つきの閉包 (neo/base/core/linalg/matrix_closure.hpp の closure_with_cycle) で全点対の最短路を求める。
// 負の閉路を通れる対には −INF の印が付くので、対角に印があれば負の閉路がある。
#include <iostream>
#include "neo/base/core/algebra/semiring.hpp"
#include "neo/base/core/linalg/matrix_closure.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using S= MinPlus<long long>;
 int V, E;
 in >> V >> E;
 Matrix<S> a(V, V);
 for(int i= 0; i < V; ++i)
  for(int j= 0; j < V; ++j) a[i][j]= i == j ? 0 : S::INF;
 for(int i= 0; i < E; ++i) {
  int s, t;
  long long d;
  in >> s >> t >> d;
  a[s][t]= min(a[s][t], d);
 }
 const Matrix<S> c= closure_with_cycle(a);
 for(int i= 0; i < V; ++i)
  if(c[i][i] < 0) return out << "NEGATIVE CYCLE" << '\n', 0;
 for(int i= 0; i < V; ++i)
  for(int j= 0; j < V; ++j) {
   if(c[i][j] >= S::INF) out << "INF";
   else out << c[i][j];
   out << (j + 1 < V ? ' ' : '\n');
  }
 return 0;
}
