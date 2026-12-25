#include <iomanip>
#include <iostream>
#include "neo/base/core/geo/Circle.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 Point<long double> A, B, C;
 in >> A >> B >> C;
 auto c= circumscribed_circle(A, B, C);
 out.fixed(12), out <<c.o.x << " " << c.o.y << " " << c.r << '\n';
 return 0;
}
