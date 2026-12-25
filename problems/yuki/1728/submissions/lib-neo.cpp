// lib.cpp の ModInt と ArrayOnDivisors を NeoLibrary の ZMod と ArrayOnDivisors に替えたもの。
#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/ArrayOnDivisors.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<int(1e9) + 7>;
 int T;
 in >> T;
 while(T--) {
  int N;
  Mint C;
  in >> N >> C;
  ArrayOnDivisors<int, int> A(N);
  A.set_totient();
  Mint ans= 0;
  for(auto [d, phi]: A) ans+= C.pow(2 * N / d) * phi;
  ans+= C.pow(N) * N, ans/= N + N;
  out << ans << '\n';
 }
 return 0;
}
