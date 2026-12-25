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
 long long pT= 0;
 for(int i= 0; i < N; ++i) {
  long long i64, D, X;
  in >> i64 >> D >> X;
  long long dT= i64 - pT;
  f.chmin_slide_win(-dT, dT);
  if(D) f.add_ramp(1, X);
  else f.add_ramp(-1, X);
  pT= i64;
 }
 out << (long long)f.min().value() << '\n';
 return 0;
}
