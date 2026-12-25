#include <iostream>
#include "neo/base/core/geo/Circle.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 Circle<long double> c, d;
 in >> c.o >> c.r >> d.o >> d.r;
 out << common_tangent(c, d).size() << '\n';
 return 0;
}
