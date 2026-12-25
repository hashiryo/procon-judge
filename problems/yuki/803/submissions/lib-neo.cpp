// https://yukicoder.me/problems/no/803
// F_2 の線形方程式とカーネル (NeoLibrary の BitMatrix で書いた写し)
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/linalg/BitMatrix.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, M, X;
 in >> N >> M >> X;
 BitMatrix A(30 + M, N);
 vector<int> b(30 + M);
 for(int i= 0; i < 30; i++) b[i]= (X >> i) & 1;
 for(int j= 0; j < N; j++) {
  int a;
  in >> a;
  for(int i= 0; i < 30; i++) A.set(i, j, (a >> i) & 1);
 }
 for(int i= 0; i < M; i++) {
  int l, r, x;
  in >> x >> l >> r, b[30 + i]= x;
  for(int j= l - 1; j <= r - 1; j++) A.set(30 + i, j);
 }
 if(A.solve(b)) out << ZMod<1000000007>(2).pow(A.kernel().height()) << '\n';
 else out << 0 << '\n';
 return 0;
}
