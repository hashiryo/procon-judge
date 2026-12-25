#include <iostream>
#include <iomanip>
#include <cmath>
#include "neo/base/core/util/golden_search.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using R= long double;
 out.fixed(10);
 int N;
 in >> N;
 int x[N], r[N];
 for(int i= 0; i < N; ++i) in >> x[i] >> r[i];
 auto f= [&](R t) {
  R ret= 1e14;
  for(int i= 0; i < N; ++i) ret= min(ret, R(r[i]) * r[i] - R(t - x[i]) * (t - x[i]));
  return sqrt(ret);
 };
 int left= -1e7, right= 1e7;
 for(int i= 0; i < N; ++i) left= max(left, x[i] - r[i]), right= min(right, x[i] + r[i]);
 out << golden_search<true>(f, left, right).second << '\n';
 return 0;
}
