#include <iostream>
#include <array>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/algo/compute/DiscreteLogAction.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<0>;
 using Aff= array<Mint, 2>;
 auto mp= [](Aff f, Mint x) { return f[0] * x + f[1]; };
 auto op= [](Aff l, Aff r) { return Aff{l[0] * r[0], l[0] * r[1] + l[1]}; };
 DiscreteLogAction log(mp, op, [](Mint x) { return x.val(); }, 1e8);
 int T;
 in >> T;
 while(T--) {
  int K;
  in >> K;
  Mint::set_mod(K);
  int ans= log(Aff{10, 2}, 2, 0) + 1;
  out << (ans ? ans : -1) << '\n';
 }
 return 0;
}
