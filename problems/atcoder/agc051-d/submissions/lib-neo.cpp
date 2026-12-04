// https://atcoder.jp/contests/agc051/tasks/agc051_d
// BEST 定理 (NeoLibrary の Matrix と det、Factorial で書いた写し)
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
 int a[4];
 cin >> a[0] >> a[1] >> a[2] >> a[3];
 for(int i= 4; i--;)
  if((a[i] ^ a[0]) & 1) return cout << 0 << '\n', 0;
 int mn= min({a[0], a[1], a[2], a[3]});
 Mint ans= 0;
 for(int x= 0; x <= mn; ++x) {
  int k= mn - x - x;
  Matrix<Mint> A(4, 4);
  Mint s= 1;
  for(int i= 4; i--;) {
   int j= (i + 1) % 4;
   int z= (a[i] - k) / 2;
   A[i][j]-= z;
   A[j][j]+= z;
   A[j][i]-= a[i] - z;
   A[i][i]+= a[i] - z;
   s*= F.finv(z);
   s*= F.finv(a[i] - z);
  }
  s*= det(submatrix_rm(A, {0}, {0}));
  for(int i= 4; i--;) s*= F.fact(A[i][i].val() - 1);
  s*= A[0][0];
  ans+= s;
 }
 cout << ans << '\n';
 return 0;
}
