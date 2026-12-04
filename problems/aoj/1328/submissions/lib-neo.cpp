// double 型の行列の連立一次方程式の verify (NeoLibrary の solve で書いた写し)
#include <cmath>
#include <iostream>
#include <vector>
#include "neo/algo/compute/linalg/solve.hpp"
#include "neo/base/core/linalg/Matrix.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 for(int d; cin >> d && d;) {
  vector m(d + 3, vector<double>(d + 1, 1));
  vector<double> v(d + 3);
  for(int i= 0; i < d + 3; ++i) cin >> v[i];
  for(int i= 0; i < d + 3; ++i)
   for(int j= 1; j <= d; ++j) m[i][j]= m[i][j - 1] * i;
  int ans= d + 2;
  [&]() {
   for(int k= 0; k + 1 < d + 3; ++k)
    for(int l= k + 1; l < d + 3; ++l) {
     Matrix<double> A(d + 1, d + 1);
     vector<double> b(d + 1);
     int ii= 0;
     for(int i= 0; i < d + 3; ++i)
      if(i != k && i != l) {
       b[ii]= v[i];
       for(int j= d + 1; j--;) A[ii][j]= m[i][j];
       ii++;
      }
     auto c= solve(A, b);
     if(!c) continue;
     double ck= 0, cl= 0;
     for(int j= 0; j <= d; ++j) ck+= (*c)[j] * m[k][j], cl+= (*c)[j] * m[l][j];
     if(abs(ck - v[k]) < 1e-5) {
      ans= l;
      return;
     }
     if(abs(cl - v[l]) < 1e-5) {
      ans= k;
      return;
     }
    }
  }();
  cout << ans << '\n';
 }
 return 0;
}
