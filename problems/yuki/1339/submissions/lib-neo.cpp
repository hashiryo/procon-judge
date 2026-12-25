#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/algo/compute/DiscreteLogAction.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<0>;
 auto f= [](Mint a, Mint b) { return a * b; };
 DiscreteLogAction log(f, f, [](Mint x) { return x.val(); }, 1e9);
 int T;
 in >> T;
 while(T--) {
  int N;
  in >> N;
  while(N % 2 == 0) N/= 2;
  while(N % 5 == 0) N/= 5;
  Mint::set_mod(N);
  out << log(10, 10, 1) + 1 << '\n';
 }
 return 0;
}
