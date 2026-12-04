// lib.cpp の ModInt と ArrayOnDivisors を NeoLibrary の ZMod と ArrayOnDivisors に替えたもの。
#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/ArrayOnDivisors.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 using Mint= ZMod<998244353>;
 long long P;
 cin >> P;
 ArrayOnDivisors<long long, Mint> a(P - 1);
 a.set_totient();
 Mint ans= 1;
 for(auto [d, phi]: a) ans+= phi * d;
 cout << ans << '\n';
 return 0;
}
