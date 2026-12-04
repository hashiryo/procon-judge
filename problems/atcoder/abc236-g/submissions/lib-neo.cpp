// (min,max) 半環 (NeoLibrary の Matrix に (min, max) の半環を渡した写し)
#include <algorithm>
#include <iostream>
#include "neo/base/core/linalg/Matrix.hpp"
using namespace std;
struct M {
 using T= int;
 static constexpr T zero() { return 1 << 30; }
 static constexpr T one() { return 0; }
 static T add(T a, T b) { return min(a, b); }
 static T mul(T a, T b) { return max(a, b); }
};
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N, T, L;
 cin >> N >> T >> L;
 Matrix<M> A(N, N);
 for(int t= 1; t <= T; t++) {
  int u, v;
  cin >> u >> v, u--, v--;
  A[v][u]= t;
 }
 A= A.pow(L);
 for(int i= 0; i < N; i++) cout << (A[i][0] == M::zero() ? -1 : A[i][0]) << " \n"[i == N - 1];
 return 0;
}
