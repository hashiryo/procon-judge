// NeoLibrary の ZMod と interpolate_iota (neo/algo/compute/poly/lagrange.hpp)。
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/algo/compute/poly/lagrange.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<int(1e9 + 9)>;
 const int SIZE= 500 * 6 + 10;
 Mint dp[SIZE]= {1};
 for(int x: {1, 5, 10, 50, 100, 500})
  for(int i= x; i < SIZE; i++) dp[i]+= dp[i - x];
 int T;
 in >> T;
 while(T--) {
  long long M;
  in >> M;
  vector<Mint> y(6);
  for(int i= 0; i <= 5; i++) y[i]= dp[M % 500 + i * 500];
  out << lagrange::interpolate_iota<Mint>(y, M / 500) << '\n';
 }
 return 0;
}
