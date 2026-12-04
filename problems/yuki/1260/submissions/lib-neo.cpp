// lib.cpp の ModInt と enumerate_quotients を NeoLibrary の ZMod と quotient.hpp の enumerate_quotients に替えたもの。
// O(√N)
#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/quotient.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 using Mint= ZMod<int(1e9 + 7)>;
 long long N;
 cin >> N;
 Mint ans= 0;
 for(auto [q, l, r]: enumerate_quotients(N)) {
  if(l == 0) continue;
  if(r - l == 1)
   for(long long n= N; n; n/= r) ans+= n % r;
  else ans+= Mint(q + N) * (r - l) - (Mint(r + 1) * r - Mint(l + 1) * l) * q / 2;
 }
 cout << ans << '\n';
 return 0;
}
