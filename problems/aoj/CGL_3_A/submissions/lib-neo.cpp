#include <iomanip>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/Polygon.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n;
 in >> n;
 vector<Point<long double>> ps(n);
 for(auto& p: ps) in >> p;
 Polygon<long double> g(ps);
 out.fixed(12), out <<g.area() << '\n';
 return 0;
}
