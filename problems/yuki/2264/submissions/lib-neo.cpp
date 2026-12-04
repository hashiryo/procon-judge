// lib.cpp の ModInt と ArrayOnDivisors を NeoLibrary の ZMod と ArrayOnDivisors に替えたもの。
#include <iostream>
#include <numeric>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/ArrayOnDivisors.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 using Mint= ZMod<998244353>;
 int N;
 Mint M;
 cin >> N >> M;
 vector<int> A(N);
 for(int i= 0; i < N; ++i) cin >> A[i];
 int l= 1;
 for(int a: A) l= lcm(l, a);
 ArrayOnDivisors<int, int> X(l);
 X.set_totient();
 Mint ans= 0;
 for(auto [d, phi]: X) {
  long long e= 0, k= l / d;
  for(int a: A) e+= gcd(a, k);
  ans+= M.pow(e) * phi;
 }
 ans/= l;
 cout << ans << '\n';
 return 0;
}
