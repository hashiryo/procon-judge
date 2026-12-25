// lib.cpp の ModInt と ArrayOnDivisors を NeoLibrary の ZMod と ArrayOnDivisors に替えたもの。
#include <iostream>
#include <numeric>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/ArrayOnDivisors.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<998244353>;
 int N;
 Mint M;
 in >> N >> M;
 vector<int> A(N);
 for(int i= 0; i < N; ++i) in >> A[i];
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
 out << ans << '\n';
 return 0;
}
