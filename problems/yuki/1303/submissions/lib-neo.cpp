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
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
using Mint= ZMod<998244353>;
signed main() {
 int N, M;
 in >> N >> M;
 Matrix<Mint> L(N, N);
 UnionFind uf(N);
 vector<int> u(M), v(M);
 for(int i= 0; i < M; ++i) in >> u[i] >> v[i], uf.unite(--u[i], --v[i]), L[u[i]][v[i]]-= 1, L[v[i]][u[i]]-= 1, L[u[i]][u[i]]+= 1, L[v[i]][v[i]]+= 1;
 if(uf.size(0) == N) {  // connected
  Matrix<Mint> M1(N, N);
  for(int i= N; i--;)
   for(int j= i; j--;)
    if(L[i][j] == 0) M1[i][j]-= 1, M1[j][i]-= 1, M1[i][i]+= 1, M1[j][j]+= 1;
  auto poly= det_of_first_degree_poly_mat(L.submatrix_rm({0}, {0}), M1.submatrix_rm({0}, {0}));
  out << 0 << '\n';
  out << poly[0] + poly[1] << '\n';
 } else {  // unconnected
  int fuben= 0, cnt= 0, mx= 0;
  for(int i= N; i--;)
   for(int j= i; j--;)
    if(!uf.same(i, j)) {
     fuben+= 2;
     if(int s= uf.size(i) * uf.size(j); mx < s) mx= s, cnt= 1;
     else if(mx == s) ++cnt;
    }
  out << fuben - mx * 2 << '\n';
  vector<vector<int>> vs(N);
  for(int i= 0; i < N; ++i) vs[uf.find(i)].push_back(i);
  Mint ans= cnt;
  for(int i= 0; i < N; ++i)
   if(int n= vs[i].size(); n != 0) {
    vs[i].pop_back();
    ans*= characteristic_polynomial(L.submatrix(vs[i], vs[i]) * -1)[0];
   }
  out << ans << '\n';
 }
 return 0;
}
