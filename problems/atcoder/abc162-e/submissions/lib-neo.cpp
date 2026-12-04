// lib.cpp の ModInt と tables.hpp の multiple_mobius を NeoLibrary の ZMod と divisor_transform に替えたもの。
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/divisor_transform.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 using Mint= ZMod<1000000007>;
 int N, K;
 cin >> N >> K;
 vector<Mint> a(K + 1);
 for(int i= 1; i <= K; ++i) a[i]= Mint(K / i).pow(N);
 multiple_mobius(a);
 Mint ans= 0;
 for(int i= 1; i <= K; ++i) ans+= a[i] * i;
 cout << ans << '\n';
 return 0;
}
