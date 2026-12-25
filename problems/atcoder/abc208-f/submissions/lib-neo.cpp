// NeoLibrary の ZMod、pow_table (neo/base/core/nt/pow_table.hpp)、interpolate_iota (neo/algo/compute/poly/lagrange.hpp)。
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
 long long N, M, K;
 in >> N >> M >> K;
 auto y= pow_table<Mint>(M + K, K);
 for(int i= M; i--;)
  for(int j= 0; j < M + K; ++j) y[j + 1]+= y[j];
 out << lagrange::interpolate_iota<Mint>(y, N) << '\n';
 return 0;
}
