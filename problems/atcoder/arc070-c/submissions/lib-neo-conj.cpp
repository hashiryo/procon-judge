// https://atcoder.jp/contests/arc070/tasks/arc070_c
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
 long long pw;
 for(int i= 0; i < N; ++i) {
  long long l, r;
  in >> l >> r;
  long long w= r - l;
  if(i) f.add_max(-w, pw, 0);
  f.add_linear(-l);
  f.chmin_slide_win(-1, 1);
  f.add_linear(l);
  pw= w;
 }
 out << (long long)-f(0).value() << '\n';
 return 0;
}
