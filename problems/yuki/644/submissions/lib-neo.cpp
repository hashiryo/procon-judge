// lib.cpp の ModInt と tables.hpp の totient_table を NeoLibrary の ZMod と totient_table に替えたもの。
#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/multiplicative_table.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 using Mint= ZMod<int(1e9 + 7)>;
 int N, M;
 cin >> N >> M;
 auto phi= totient_table<int>(N);
 Mint ans= 0;
 for(int i= 2; i <= N / M; i++) ans+= phi[i];
 for(int i= 1; i <= N - 2; i++) ans*= i;
 ans*= 2;
 cout << ans << '\n';
 return 0;
}
