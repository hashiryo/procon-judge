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
 vector<Point<int>> ps(n);
 for(auto& p: ps) in >> p;
 Polygon<int> g(ps);
 out << g.is_convex() << '\n';
 return 0;
}
