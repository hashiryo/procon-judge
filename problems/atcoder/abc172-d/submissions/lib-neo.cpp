// O(N^(2/3)log^(1/3)N))
#include <iostream>
#include "neo/base/core/nt/DirichletSeries.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 long long N;
 in >> N;
 out << get_Id<long long>(N).square().sum() << '\n';
 return 0;
}
