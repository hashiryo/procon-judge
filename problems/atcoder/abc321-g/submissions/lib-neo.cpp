#include <iostream>
#include <numeric>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/set_fps/subset_convolve.hpp"
#include "neo/base/core/set_fps/log.hpp"
#include "neo/base/core/set_fps/zeta.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Z= ZMod<998244353>;
 int N, M;
 in >> N >> M;
 int n= 1 << N;
 vector<int> r(n), b(n);
 for(int i= 0, R; i < M; ++i) in >> R, --R, r[1 << R]+= 1;
 for(int i= 0, B; i < M; ++i) in >> B, --B, b[1 << B]+= 1;
 sps::subset_zeta(r), sps::subset_zeta(b);
 vector<Z> fact(M + 1, Z(1));
 for(int i= 1; i <= M; ++i) fact[i]= fact[i - 1] * i;
 vector<Z> f(n);
 for(int s= n; s--;) {
  if(r[s] != b[s]) continue;
  f[s]= fact[r[s]];
 }
 auto ans= sps::convolve(f, sps::log(f));
 out << ans[n - 1] * fact[M].inv() << '\n';
 return 0;
}
