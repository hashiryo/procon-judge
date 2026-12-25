// (min,max) 半環 (NeoLibrary の Matrix に (min, max) の半環を渡した写し)
#include <algorithm>
#include <iostream>
#include "neo/base/core/linalg/Matrix.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
struct M {
 using T= int;
 static constexpr T zero() { return 1 << 30; }
 static constexpr T one() { return 0; }
 static T add(T a, T b) { return min(a, b); }
 static T mul(T a, T b) { return max(a, b); }
};
signed main() {
 int N, T, L;
 in >> N >> T >> L;
 Matrix<M> A(N, N);
 for(int t= 1; t <= T; t++) {
  int u, v;
  in >> u >> v, u--, v--;
  A[v][u]= t;
 }
 A= A.pow(L);
 for(int i= 0; i < N; i++) out << (A[i][0] == M::zero() ? -1 : A[i][0]) << " \n"[i == N - 1];
 return 0;
}
