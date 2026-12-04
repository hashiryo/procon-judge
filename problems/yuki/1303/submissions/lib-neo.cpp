// https://yukicoder.me/problems/no/1303
// 固有値と行列木定理 (NeoLibrary の characteristic_polynomial、det_of_first_degree_poly_mat、UnionFind で書いた写し)
#include <algorithm>
#include <iostream>
#include <numeric>
#include <vector>
#include "neo/algo/compute/linalg/characteristic_polynomial.hpp"
#include "neo/algo/compute/linalg/det_of_first_degree_poly_mat.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/linalg/Matrix.hpp"
#include "neo/base/ds/set/UnionFind.hpp"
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
// 行と列の番号を並べた rows、cols を選んだ小行列 (今の Library の submatrix と同じ)。
template <class T> Matrix<T> submatrix(const Matrix<T>& a, const vector<int>& rows, const vector<int>& cols) {
 Matrix<T> r(rows.size(), cols.size());
 for(int i= rows.size(); i--;)
  for(int j= cols.size(); j--;) r[i][j]= a[rows[i]][cols[j]];
 return r;
}
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N, M;
 cin >> N >> M;
 Matrix<Mint> L(N, N);
 UnionFind uf(N);
 vector<int> u(M), v(M);
 for(int i= 0; i < M; ++i) cin >> u[i] >> v[i], uf.unite(--u[i], --v[i]), L[u[i]][v[i]]-= 1, L[v[i]][u[i]]-= 1, L[u[i]][u[i]]+= 1, L[v[i]][v[i]]+= 1;
 if(uf.size(0) == N) {  // connected
  Matrix<Mint> M1(N, N);
  for(int i= N; i--;)
   for(int j= i; j--;)
    if(L[i][j] == 0) M1[i][j]-= 1, M1[j][i]-= 1, M1[i][i]+= 1, M1[j][j]+= 1;
  auto poly= det_of_first_degree_poly_mat(submatrix_rm(L, {0}, {0}), submatrix_rm(M1, {0}, {0}));
  cout << 0 << '\n';
  cout << poly[0] + poly[1] << '\n';
 } else {  // unconnected
  int fuben= 0, cnt= 0, mx= 0;
  for(int i= N; i--;)
   for(int j= i; j--;)
    if(!uf.same(i, j)) {
     fuben+= 2;
     if(int s= uf.size(i) * uf.size(j); mx < s) mx= s, cnt= 1;
     else if(mx == s) ++cnt;
    }
  cout << fuben - mx * 2 << '\n';
  vector<vector<int>> vs(N);
  for(int i= 0; i < N; ++i) vs[uf.find(i)].push_back(i);
  Mint ans= cnt;
  for(int i= 0; i < N; ++i)
   if(int n= vs[i].size(); n != 0) {
    vs[i].pop_back();
    ans*= characteristic_polynomial(submatrix(L, vs[i], vs[i]) * -1)[0];
   }
  cout << ans << '\n';
 }
 return 0;
}
