// lib.cpp の ModInt と tables.hpp の multiple_mobius を NeoLibrary の ZMod と divisor_transform に替えたもの。
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/divisor_transform.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<1000000007>;
 int N, K;
 in >> N >> K;
 vector<Mint> a(K + 1);
 for(int i= 1; i <= K; ++i) a[i]= Mint(K / i).pow(N);
 multiple_mobius(a);
 Mint ans= 0;
 for(int i= 1; i <= K; ++i) ans+= a[i] * i;
 out << ans << '\n';
 return 0;
}
