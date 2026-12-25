#include <iostream>
#include <numeric>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/set_fps/exp.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Z= ZMod<998244353>;
 long long N, M;
 in >> N >> M;
 long long S= 1 << N;
 vector<long long> D(N), f(S);
 for(int i= 0; i < N; ++i) in >> D[i];
 f[0]= 1;
 for(int i= 0, I= 1; i < N; ++i, I<<= 1)
  for(int s= 0; s < I; ++s) {
   long long g= gcd(f[s], D[i]), a= D[i] / g;
   f[s | I]= a <= M / f[s] ? a * f[s] : M + 1;
  }
 vector<Z> fact(N + 1, Z(1));
 for(int i= 1; i <= N; ++i) fact[i]= fact[i - 1] * i;
 vector<Z> g(S);
 for(int s= 1; s < S; ++s) {
  int n= __builtin_popcount(s);
  Z tmp= fact[n - 1] * Z(M / f[s]);
  g[s]= n & 1 ? tmp : -tmp;
 }
 out << sps::exp(g)[S - 1] << '\n';
 return 0;
}
