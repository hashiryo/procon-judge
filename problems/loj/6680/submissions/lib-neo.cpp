// lib.cpp の ModInt と tables.hpp の multiplicative_table を NeoLibrary の ZMod と multiplicative_table に替えたもの。
#include <iostream>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/multiplicative_table.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<998244353>;
 int n;
 in >> n;
 auto a= [](int p, short e) {
  Mint ret= 1;
  for(; e; --e) ret+= (p ^ e);
  return ret;
 };
 auto b= [](int p, short e) {
  Mint ret= 0, pw= 1;
  for(; e; --e) ret+= pw * (p ^ e), pw*= p;
  return ret+= pw, ret;
 };
 auto A= multiplicative_table<Mint>(n, a);
 auto B= multiplicative_table<Mint>(n, b);
 vector<Mint> f(n + 1);
 for(int i= 1; i <= n; ++i) f[i]= B[i] * 2 - A[i];
 for(int i= 1; i <= n; ++i) f[i]+= f[i - 1];
 unsigned ans= 0;
 for(int i= 1; i <= n; ++i) ans^= f[i].val();
 out << ans << '\n';
 return 0;
}
