#include <iomanip>
#include <iostream>
#include "neo/base/core/geo/Circle.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using R= long double;
 Point<R> p;
 in >> p;
 Circle<R> c;
 in >> c.o >> c.r;
 auto ls= c.tangent(p);
 Point<R> p1= cross_points(c, ls[0])[0], p2= cross_points(c, ls[1])[0];
 if(p2 < p1) swap(p1, p2);
 out.fixed(12), out <<p1.x << " " << p1.y << '\n' << p2.x << " " << p2.y << '\n';
 return 0;
}
