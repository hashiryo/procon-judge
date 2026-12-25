// https://atcoder.jp/contests/agc051/tasks/agc051_d
// BEST 定理 (NeoLibrary の Matrix と det、Factorial で書いた写し)
#include <algorithm>
#include <iostream>
#include <vector>
#include "neo/algo/compute/linalg/det.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/linalg/Matrix.hpp"
#include "neo/base/core/nt/factorial.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
using Mint= ZMod<998244353>;
signed main() {
 Factorial<Mint> F;
 int a[4];
 in >> a[0] >> a[1] >> a[2] >> a[3];
 for(int i= 4; i--;)
  if((a[i] ^ a[0]) & 1) return out << 0 << '\n', 0;
 int mn= min({a[0], a[1], a[2], a[3]});
 Mint ans= 0;
 for(int x= 0; x <= mn; ++x) {
  int k= mn - x - x;
  Matrix<Mint> A(4, 4);
  Mint s= 1;
  for(int i= 4; i--;) {
   int j= (i + 1) % 4;
   int z= (a[i] - k) / 2;
   A[i][j]-= z;
   A[j][j]+= z;
   A[j][i]-= a[i] - z;
   A[i][i]+= a[i] - z;
   s*= F.finv(z);
   s*= F.finv(a[i] - z);
  }
  s*= det(A.submatrix_rm({0}, {0}));
  for(int i= 4; i--;) s*= F.fact(A[i][i].val() - 1);
  s*= A[0][0];
  ans+= s;
 }
 out << ans << '\n';
 return 0;
}
