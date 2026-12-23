// オイラー閉路の数 (BEST 定理)。NeoLibrary の Matrix と det、Factorial で書いた写し。
#include <algorithm>
#include <utility>
#include <vector>
#include "neo/algo/compute/linalg/det.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
#include "neo/base/core/linalg/Matrix.hpp"
#include "neo/base/core/nt/factorial.hpp"
using namespace std;
using Mint= ZMod<998244353>;
signed main() {
 ScannerSimd scan;
 Printer print;
 Factorial<Mint> F;
 int N, M;
 scan >> N >> M;
 vector<pair<int, int>> es(M);
 scan >> es;
 Matrix<Mint> A(N, N);
 vector<int> in(N), out(N);
 int r= 0;
 for(auto [u, v]: es) {
  A[u][v]-= 1;
  A[v][v]+= 1;
  ++out[u];
  ++in[v];
  r= u;
 }
 vector<int> rm= {r};
 Mint ans= 1;
 for(int i= N; i--;) {
  if(in[i] != out[i]) return print << 0 << '\n', 0;
  if(in[i]) ans*= F.fact(in[i] - 1);
  else rm.push_back(i);
 }
 ans*= det(A.submatrix_rm(rm, rm));
 print << ans << '\n';
 return 0;
}
