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
// 行と列の番号を並べた rows、cols を除いた小行列 (今の Library の submatrix_rm と同じ)。
template <class T> Matrix<T> submatrix_rm(const Matrix<T>& a, vector<int> rows, vector<int> cols) {
 sort(rows.begin(), rows.end()), rows.erase(unique(rows.begin(), rows.end()), rows.end());
 sort(cols.begin(), cols.end()), cols.erase(unique(cols.begin(), cols.end()), cols.end());
 vector<int> rs, cs;
 for(int i= 0, j= 0; i < a.height(); ++i) {
  if(j < (int)rows.size() && rows[j] == i) ++j;
  else rs.push_back(i);
 }
 for(int i= 0, j= 0; i < a.width(); ++i) {
  if(j < (int)cols.size() && cols[j] == i) ++j;
  else cs.push_back(i);
 }
 Matrix<T> r(rs.size(), cs.size());
 for(int i= 0; i < (int)rs.size(); ++i)
  for(int j= 0; j < (int)cs.size(); ++j) r[i][j]= a[rs[i]][cs[j]];
 return r;
}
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
 ans*= det(submatrix_rm(A, rm, rm));
 cout << ans << '\n';
 return 0;
}
