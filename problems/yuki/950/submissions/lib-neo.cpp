#include <iostream>
#include "mylib/algebra/ModInt_Runtime.hpp"
#include "mylib/algebra/Matrix.hpp"
#include "neo/algo/compute/DiscreteLogAction.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ModInt_Runtime<int>;
 using Mat= Matrix<Mint>;
 int p;
 in >> p;
 Mint::set_mod(p);
 Mat A(2, 2), B(2, 2);
 for(int i= 0; i < 2; ++i)
  for(int j= 0; j < 2; ++j) in >> A[i][j];
 for(int i= 0; i < 2; ++i)
  for(int j= 0; j < 2; ++j) in >> B[i][j];
 auto g= [](Mat a, Mat b) { return a * b; };
 DiscreteLogAction log1(g, g, [](Mat x) { return x[0][0].val(); }, 2ll * p + 1);
 Mint detA= A[0][0] * A[1][1] - A[0][1] * A[1][0];
 if(detA == Mint()) {
  int ans= log1(A, A, B) + 1;
  out << (ans ? ans : -1) << '\n';
  return 0;
 }
 Mint detB= B[0][0] * B[1][1] - B[0][1] * B[1][0];
 auto f= [](Mint a, Mint b) { return a * b; };
 DiscreteLogAction log2(f, f, [](Mint x) { return x.val(); }, p);
 int m= log2(detA, detA, 1) + 1, r= log2(detA, detA, detB) + 1;
 if(m == 0 || r == 0) {
  out << -1 << '\n';
  return 0;
 }
 long long q= log1(A.pow(m), A.pow(r), B);
 out << (q < 0 ? -1 : int64_t(m) * q + r) << '\n';
 return 0;
}
