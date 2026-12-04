// lib.cpp の OrderFp と ArrayOnDivisors を NeoLibrary の OrderFp と ArrayOnDivisors に替えたもの。
// NeoLibrary の OrderFp は素因数を外に出さないので、ArrayOnDivisors には P - 1 をそのまま渡す (同じ分解になる)。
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
 ArrayOnDivisors<long long, long long> x(P - 1);
 for(int i= 0; i < N; ++i) ++x[a[i]];
 x.divisor_zeta();
 long long ans= 0;
 for(int i= 0; i < N; ++i) ans+= x[a[i]];
 cout << ans << '\n';
 return 0;
}
