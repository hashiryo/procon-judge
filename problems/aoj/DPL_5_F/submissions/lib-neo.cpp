// lib.cpp の FactorialPrecalculation と ModInt を NeoLibrary の Factorial と ZMod に替えたもの。
#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/factorial.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n, k;
 in >> n >> k;
 using Mint= ZMod<int(1e9 + 7)>;
 Factorial<Mint> F;
 out << F.nHr(k, n - k) << '\n';
 return 0;
}
