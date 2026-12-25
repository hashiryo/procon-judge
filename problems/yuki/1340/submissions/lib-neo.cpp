// https://yukicoder.me/problems/no/1340
// (or, and) の半環の行列累乗 (NeoLibrary の Matrix に半環を渡した写し。今の Library は bool、こちらは 0 と 1 の unsigned)
#include <iostream>
#include <vector>
#include "neo/base/core/linalg/Matrix.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
struct Rig {
 using T= unsigned;
 static constexpr T zero() { return 0; }
 static constexpr T one() { return 1; }
 static T add(T a, T b) { return a | b; }
 static T mul(T a, T b) { return a & b; }
};
signed main() {
 long long N, M, T;
 in >> N >> M >> T;
 Matrix<Rig> A(N, N);
 while(M--) {
  int a, b;
  in >> a >> b;
  A[b][a]= 1;
 }
 auto B= A.pow(T);
 int ans= 0;
 for(int i= 0; i < N; i++) ans+= B[i][0];
 out << ans << '\n';
 return 0;
}
