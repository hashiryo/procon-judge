#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/DirichletSeries.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<998244353>;
 uint64_t n;
 in >> n;
 out << (Mint(1) / (Mint(2) - get_1<Mint>(n))).sum() << '\n';
 return 0;
}
