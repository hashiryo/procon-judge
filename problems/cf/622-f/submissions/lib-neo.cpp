// NeoLibrary の ZMod、pow_table、interpolate_iota。
#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/pow_table.hpp"
#include "neo/algo/compute/poly/lagrange.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<int(1e9 + 7)>;
 int n, k;
 in >> n >> k;
 auto y= pow_table<Mint>(k + 1, k);
 for(int i= 0; i < k + 1; ++i) y[i + 1]+= y[i];
 out << lagrange::interpolate_iota<Mint>(y, n) - y[0] << '\n';
 return 0;
}
