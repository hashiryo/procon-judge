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
 long long pT= 0;
 for(int i= 0; i < N; ++i) {
  long long i64, D, X;
  in >> i64 >> D >> X;
  long long dT= i64 - pT;
  f.add_abs(dT, 0);
  f.add_linear(-X);
  if(D) f.chmin_slide_win(0, 1);
  else f.chmin_slide_win(-1, 0);
  f.add_linear(X);
  pT= i64;
 }
 out << (long long)-f(0).value() << '\n';
 return 0;
}
