#include <iomanip>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/intersection_area.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 Circle<long double> c;
 int n;
 in >> n >> c.r;
 vector<Point<long double>> ps(n);
 for(auto& p: ps) in >> p;
 out.fixed(12), out <<intersection_area(c, Polygon<long double>(ps)) << '\n';
 return 0;
}
