#include <iostream>
#include <vector>
#include "neo/algo/compute/linalg/det_of_first_degree_poly_mat.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/linalg/Matrix.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<998244353>;
 int N;
 in >> N;
 vector<int> P(N);
 for(int i= 0; i < N; ++i) in >> P[i];
 Matrix<Mint> M0(N, N), M1(N, N);
 for(int i= N; i--;)
  for(int j= i; j--;) {
   if(P[i] > P[j]) M0[i][j]= M0[j][i]= -1, M0[i][i]+= 1, M0[j][j]+= 1;
   else M1[i][j]= M1[j][i]= -1, M1[i][i]+= 1, M1[j][j]+= 1;
  }
 Matrix<Mint> M0s(N - 1, N - 1), M1s(N - 1, N - 1);
 for(int i= 0; i + 1 < N; ++i)
  for(int j= 0; j + 1 < N; ++j) M0s[i][j]= M0[i + 1][j + 1], M1s[i][j]= M1[i + 1][j + 1];
 auto p= det_of_first_degree_poly_mat(M0s, M1s);
 for(int k= 0; k < N; ++k) out << p[k] << " \n"[k + 1 == N];
 return 0;
}
