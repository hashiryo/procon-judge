#include <iostream>
#include "neo/algo/optimize/slope/PiecewiseLinearConvex.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 PiecewiseLinearConvex<long long> f;
 int pA;
 for(int i= 0; i < N; ++i) {
  int A;
  in >> A;
  if(i) f.shift(max(A - pA, 0)), f.chmin_cum();
  f.add_abs(1, 0), f.add_abs(1, A);
  pA= A;
 }
 out << (long long)f.min().value() << '\n';
 return 0;
}
