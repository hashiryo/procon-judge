// lib.cpp の ModInt と tables.hpp の mobius_table を NeoLibrary の ZMod と mobius_table に替えたもの。
#include <iostream>
#include <cmath>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/multiplicative_table.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 using Mint= ZMod<998244353>;
 auto F= [](uint64_t n) {
  Mint S= 0;
  for(uint64_t x= sqrt(n); x; --x) S+= x * (1 + 2 * (uint64_t)sqrt(n - x * x));
  return S;
 };
 uint64_t N;
 cin >> N;
 uint64_t sqrtN= sqrt(N);
 auto mu= mobius_table<int>(sqrtN);
 Mint ans= 0;
 for(int d= 1; d <= sqrtN; d++) ans+= F(N / d / d) * d * mu[d];
 cout << ans * 24 - 16 << '\n';
 return 0;
}
