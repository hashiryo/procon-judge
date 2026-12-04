// lib.cpp の FactorialPrecalculation と ModInt を NeoLibrary の Factorial と ZMod に替えたもの。
#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/factorial.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 int n, k;
 cin >> n >> k;
 using Mint= ZMod<int(1e9 + 7)>;
 Factorial<Mint> F;
 cout << F.nHr(k, n - k) << '\n';
 return 0;
}
