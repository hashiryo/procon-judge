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
 for(int i= 0; i < N; ++i) {
  int P;
  in >> P;
  f.add_abs(1, P);
  f.chmin_cum(true);
 }
 out << (long long)f(0).value() << '\n';
 return 0;
}
