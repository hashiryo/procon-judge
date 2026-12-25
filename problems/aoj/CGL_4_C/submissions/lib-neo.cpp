#include <iomanip>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/Convex.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 out.fixed(12);
 using P= Point<long double>;
 int n;
 in >> n;
 vector<P> ps(n);
 for(auto& p: ps) in >> p;
 Convex<long double> g(ps);
 int q;
 in >> q;
 while(q--) {
  P lp, lq;
  in >> lp >> lq;
  out << g.cut(line_through(lp, lq)).area() << '\n';
 }
 return 0;
}
