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
 DiscreteLogAction log(mp, op, [](Mint x) { return x.val(); }, 1e9);
 int T;
 in >> T;
 while(T--) {
  int P, A, B, S, G;
  in >> P >> A >> B >> S >> G;
  Mint::set_mod(P);
  out << log(Aff{A, B}, S, G) << '\n';
 }
 return 0;
}
