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
 using Mint= ZMod<998244353>;
 long long P;
 in >> P;
 ArrayOnDivisors<long long, Mint> a(P - 1);
 a.set_totient();
 Mint ans= 1;
 for(auto [d, phi]: a) ans+= phi * d;
 out << ans << '\n';
 return 0;
}
