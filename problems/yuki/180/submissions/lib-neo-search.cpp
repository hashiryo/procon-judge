#include <iostream>
#include <vector>
#include "neo/base/core/util/fibonacci_search.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 long long a[N], b[N];
 for(int i= 0; i < N; ++i) in >> a[i] >> b[i];
 auto f= [&](long long n) {
  long long mx= 0, mi= 1e18;
  for(int i= 0; i < N; ++i) {
   long long tmp= a[i] + b[i] * n;
   mx= max(mx, tmp);
   mi= min(mi, tmp);
  }
  return (mx - mi) * 2 + n;
 };
 auto [x, fx]= fibonacci_search<false>(f, 1, 1e9);
 out << x;
 return 0;
}
