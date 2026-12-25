// https://atcoder.jp/contests/abc336/tasks/abc336_g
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
Scanner scanner;
Printer printer;
using Mint= ZMod<998244353>;
signed main() {
 Factorial<Mint> F;
 Matrix<Mint> A(8, 8);
 vector<int> in(8), out(8);
 Mint ans= 1;
 int r= 0;
 int N= 0;
 for(int s= 0; s < 16; ++s) {
  int u= s >> 1, v= s & 7, X;
  scanner >> X;
  N+= X;
  A[u][v]-= X;
  A[v][v]+= X;
  out[u]+= X;
  in[v]+= X;
  ans*= F.finv(X);
  if(X) r= u;
 }
 int s= -1, t= -1;
 for(int i= 8; i--;) {
  int tmp= in[i] - out[i];
  if(abs(tmp) > 1) {
   s= -2;
  } else if(tmp == 1) {
   if(s == -1) s= i;
   else s= -2;
  } else if(tmp == -1) {
   if(t == -1) t= i;
   else s= -2;
  }
 }
 if(s == -2) return printer << 0 << '\n', 0;
 if(s != -1) {
  A[s][t]-= 1;
  A[t][t]+= 1;
  ++out[s];
  ++in[t];
 } else {
  ans*= N;
 }
 vector<int> rm= {r};
 for(int i= 8; i--;)
  if(out[i]) ans*= F.fact(out[i] - 1);
  else rm.push_back(i);
 ans*= det(A.submatrix_rm(rm, rm));
 printer << ans << '\n';
 return 0;
}
