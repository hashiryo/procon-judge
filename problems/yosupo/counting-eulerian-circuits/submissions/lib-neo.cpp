// オイラー閉路の数 (BEST 定理)。NeoLibrary の Matrix と det、Factorial で書いた写し。
#include <algorithm>
#include <iostream>
#include <vector>
#include "neo/algo/compute/linalg/det.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/linalg/Matrix.hpp"
#include "neo/base/core/nt/factorial.hpp"
using namespace std;
using Mint= ZMod<998244353>;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 Factorial<Mint> F;
 int N, M;
 cin >> N >> M;
 Matrix<Mint> A(N, N);
 vector<int> in(N), out(N);
 int r= 0;
 for(int i= 0; i < M; ++i) {
  int u, v;
  cin >> u >> v;
  A[u][v]-= 1;
  A[v][v]+= 1;
  ++out[u];
  ++in[v];
  r= u;
 }
 vector<int> rm= {r};
 Mint ans= 1;
 for(int i= N; i--;) {
  if(in[i] != out[i]) return cout << 0 << '\n', 0;
  if(in[i]) ans*= F.fact(in[i] - 1);
  else rm.push_back(i);
 }
 ans*= det(A.submatrix_rm(rm, rm));
 cout << ans << '\n';
 return 0;
}
