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
 for(int i= 0; i < N; ++i) {
  int P;
  in >> P;
  f.add_linear(-P);
  f.chmin_slide_win(-1, 1);
  f.add_linear(P);
  f.add_inf();
 }
 out << (long long)-f.min().value() << '\n';
 return 0;
}
