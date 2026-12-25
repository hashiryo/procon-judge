#include <iostream>
#include "neo/base/core/util/fibonacci_search.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int T;
 in >> T;
 for(; T--;) {
  int A, B, C, X, Y, Z, W;
  in >> A >> B >> C >> X >> Y >> Z >> W;
  long long ans= 0;
  for(int a= min(A, B) + 1; a--;) {
   auto f= [&](int b) {
    long long D= min(A - a, C - b), E= B - a - b, F= min(D, E);
    return D * Z + F * max(0, W - Z) + (long long)b * Y + (long long)a * X;
   };
   auto [x, fx]= fibonacci_search<true>(f, 0, min(B - a, C));
   ans= max(ans, fx);
  }
  out << ans << '\n';
 }
 return 0;
}
