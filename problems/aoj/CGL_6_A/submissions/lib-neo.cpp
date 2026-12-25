#include <iostream>
#include <vector>
#include "neo/algo/compute/geo/count_axis_parallel_intersections.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n;
 in >> n;
 vector<Segment<long long>> ss(n);
 for(auto& s: ss) in >> s.p >> s.q;
 out << count_axis_parallel_intersections(ss) << '\n';
 return 0;
}
