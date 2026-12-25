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
 f.add_inf(), f.add_inf(true);
 int pA;
 for(int i= 0; i < N; ++i) {
  int A;
  in >> A;
  if(i) f.add_linear(max(A - pA, 0)), f.add_inf(true);
  f.chmin_slide_win(-1, 1);
  f.add_linear(-A);
  f.chmin_slide_win(-1, 1);
  f.add_linear(A);
  pA= A;
 }
 out << (long long)-f(0).value() << '\n';
 return 0;
}
