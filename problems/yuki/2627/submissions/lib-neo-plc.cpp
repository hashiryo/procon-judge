#include <iostream>
#include "neo/algo/optimize/slope/PiecewiseLinearConvex.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 long long N, K, L, U;
 in >> N >> K >> L >> U;
 PiecewiseLinearConvex<long long> f;
 vector<long long> vl[K], vu[K];
 for(int i= 0; i < N; ++i) {
  long long A;
  in >> A;
  long long xl= L > A ? (A - L + 1) / K - 1 : (A - L) / K;
  f.add_ramp(1, xl);
  vl[((A - L) % K + K + 1) % K].push_back(xl);
  long long xu= U < A ? (A - U - 1) / K + 1 : (A - U) / K;
  f.add_ramp(-1, xu);
  vu[((A - U) % K + K) % K].push_back(xu);
 }

 long long ans= f.min().value();
 for(int i= 1; i < K; ++i) {
  for(long long x: vl[i]) f.subtract_ramp(1, x), f.add_ramp(1, x - 1);
  for(long long x: vu[i]) f.subtract_ramp(-1, x), f.add_ramp(-1, x - 1);
  ans= min(ans, (long long)f.min().value());
 }
 out << ans << '\n';
 return 0;
}
