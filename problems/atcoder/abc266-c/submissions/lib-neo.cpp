#include <iostream>
#include "neo/base/core/geo/Point.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using P= Point<int>;
 P p[4];
 for(auto& q: p) in >> q;
 bool ok= true;
 for(int i= 0; i < 4; ++i)
  if(ccw(p[i], p[(i + 1) % 4], p[(i + 2) % 4]) != Ccw::counter_clockwise) ok= false;
 out << (ok ? "Yes" : "No") << '\n';
 return 0;
}
