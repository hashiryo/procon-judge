// lib.cpp の OrderFp と ArrayOnDivisors を NeoLibrary の OrderFp と ArrayOnDivisors に替えたもの。
// OrderFp::factors() が P - 1 の素因数分解を返すので、ArrayOnDivisors にはそれを渡す (P - 1 の分解は 1 回で済む)。
#include <iostream>
#include <vector>
#include "neo/algo/compute/nt/order_fp.hpp"
#include "neo/base/core/nt/ArrayOnDivisors.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 long long N, P;
 cin >> N >> P;
 vector<long long> a(N);
 OrderFp ord(P);
 for(int i= 0; i < N; i++) {
  long long A;
  cin >> A;
  a[i]= ord(A);
 }
 ArrayOnDivisors<long long, long long> x(P - 1, ord.factors());
 for(int i= 0; i < N; ++i) ++x[a[i]];
 x.divisor_zeta();
 long long ans= 0;
 for(int i= 0; i < N; ++i) ans+= x[a[i]];
 cout << ans << '\n';
 return 0;
}
