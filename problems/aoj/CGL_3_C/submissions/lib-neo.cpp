#include <iostream>
#include <vector>
#include "neo/base/core/geo/Polygon.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using P= Point<int>;
 int n;
 in >> n;
 vector<P> ps(n);
 for(auto& p: ps) in >> p;
 Polygon<int> g(ps);
 int q;
 in >> q;
 while(q--) {
  P p;
  in >> p;
  out << g.where(p) + 1 << '\n';
 }
 return 0;
}
