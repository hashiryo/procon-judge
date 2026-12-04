// https://atcoder.jp/contests/abc336/tasks/abc336_g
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
 Matrix<Mint> A(8, 8);
 vector<int> in(8), out(8);
 Mint ans= 1;
 int r= 0;
 int N= 0;
 for(int s= 0; s < 16; ++s) {
  int u= s >> 1, v= s & 7, X;
  cin >> X;
  N+= X;
  A[u][v]-= X;
  A[v][v]+= X;
  out[u]+= X;
  in[v]+= X;
  ans*= F.finv(X);
  if(X) r= u;
 }
 int s= -1, t= -1;
 for(int i= 8; i--;) {
  int tmp= in[i] - out[i];
  if(abs(tmp) > 1) {
   s= -2;
  } else if(tmp == 1) {
   if(s == -1) s= i;
   else s= -2;
  } else if(tmp == -1) {
   if(t == -1) t= i;
   else s= -2;
  }
 }
 if(s == -2) return cout << 0 << '\n', 0;
 if(s != -1) {
  A[s][t]-= 1;
  A[t][t]+= 1;
  ++out[s];
  ++in[t];
 } else {
  ans*= N;
 }
 vector<int> rm= {r};
 for(int i= 8; i--;)
  if(out[i]) ans*= F.fact(out[i] - 1);
  else rm.push_back(i);
 ans*= det(submatrix_rm(A, rm, rm));
 cout << ans << '\n';
 return 0;
}
