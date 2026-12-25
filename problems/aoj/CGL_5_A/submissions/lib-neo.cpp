#include <iomanip>
#include <iostream>
#include <vector>
#include "neo/base/core/geo/closest_pair.hpp"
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
 auto [p, q]= closest_pair(ps);
 out.fixed(12), out <<dist(p, q) << '\n';
 return 0;
}
