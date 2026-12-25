// lib.cpp の ModInt と tables.hpp の gcd_convolve を NeoLibrary の ZMod と divisor_transform に替えたもの。
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/divisor_transform.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
// O(MAX_A log log MAX_A)

signed main() {
 using Mint= ZMod<998244353>;
 const int MAX_A= 1e6;
 int N;
 in >> N;
 vector<Mint> c(MAX_A + 1, 0);
 Mint sum= 0;
 for(int i= 0, A; i < N; i++) in >> A, c[A]+= A, sum+= A;
 auto tmp= gcd_convolve(c, c);
 Mint sum2= 0;
 for(int d= 1; d <= MAX_A; d++) sum2+= tmp[d] / d;
 out << (sum2 - sum) / 2 << '\n';
 return 0;
}
