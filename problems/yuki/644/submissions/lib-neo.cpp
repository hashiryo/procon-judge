// lib.cpp の ModInt と tables.hpp の totient_table を NeoLibrary の ZMod と totient_table に替えたもの。
#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/multiplicative_table.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<int(1e9 + 7)>;
 int N, M;
 in >> N >> M;
 auto phi= totient_table<int>(N);
 Mint ans= 0;
 for(int i= 2; i <= N / M; i++) ans+= phi[i];
 for(int i= 1; i <= N - 2; i++) ans*= i;
 ans*= 2;
 out << ans << '\n';
 return 0;
}
