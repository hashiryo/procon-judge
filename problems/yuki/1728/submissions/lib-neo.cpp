// lib.cpp の ModInt と ArrayOnDivisors を NeoLibrary の ZMod と ArrayOnDivisors に替えたもの。
#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/ArrayOnDivisors.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 using Mint= ZMod<int(1e9) + 7>;
 int T;
 cin >> T;
 while(T--) {
  int N;
  Mint C;
  cin >> N >> C;
  ArrayOnDivisors<int, int> A(N);
  A.set_totient();
  Mint ans= 0;
  for(auto [d, phi]: A) ans+= C.pow(2 * N / d) * phi;
  ans+= C.pow(N) * N, ans/= N + N;
  cout << ans << '\n';
 }
 return 0;
}
