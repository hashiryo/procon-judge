#include <iomanip>
#include <iostream>
#include "neo/base/core/geo/intersection_area.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 Circle<long double> c, d;
 in >> c.o >> c.r >> d.o >> d.r;
 out.fixed(12), out <<intersection_area(c, d) << '\n';
 return 0;
}
