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
 int n;
 in >> n;
 vector<Point<long double>> ps(n);
 for(auto& p: ps) in >> p;
 Convex<long double> g(ps);
 out.fixed(12), out <<g.diameter() << '\n';
 return 0;
}
