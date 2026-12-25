#include <iostream>
#include "neo/base/core/nt/DirichletSeries.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<int(1e9 + 7)>;
 int N;
 in >> N;
 auto zeta= get_1<Mint>(N), d= zeta.square();
 Mint x= d.sum();                         // zeta(s)^2
 Mint y= (zeta * d).sum();                // zeta(s)^3
 Mint z= (zeta * get_Id<Mint>(N)).sum();  // zeta(s) * zeta(s-1)
 Mint A= y - x - x + N;                   // #{(a,b,c): distinct ∧ a|b|c}
 Mint B= z + z - x * 4 + N + N;           // #{(a,b,c): distinct ∧ b|a ∧ b|c}
 Mint C= (x - N) * (N - 2);               // #{(a,b,c): distinct ∧ b|c}
 out << C - A - B << '\n';
 return 0;
}
