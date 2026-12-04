// https://yukicoder.me/problems/no/1340
// (or, and) の半環の行列累乗 (NeoLibrary の Matrix に半環を渡した写し。今の Library は bool、こちらは 0 と 1 の unsigned)
#include <iostream>
#include <vector>
#include "neo/base/core/linalg/Matrix.hpp"
using namespace std;
struct Rig {
 using T= unsigned;
 static constexpr T zero() { return 0; }
 static constexpr T one() { return 1; }
 static T add(T a, T b) { return a | b; }
 static T mul(T a, T b) { return a & b; }
};
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 long long N, M, T;
 cin >> N >> M >> T;
 Matrix<Rig> A(N, N);
 while(M--) {
  int a, b;
  cin >> a >> b;
  A[b][a]= 1;
 }
 auto B= A.pow(T);
 int ans= 0;
 for(int i= 0; i < N; i++) ans+= B[i][0];
 cout << ans << '\n';
 return 0;
}
