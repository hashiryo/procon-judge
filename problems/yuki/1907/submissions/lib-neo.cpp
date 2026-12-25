#include <iostream>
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
 Matrix<Mint> M0(N, N), M1(N, N);
 for(int i= 0; i < N; ++i)
  for(int j= 0; j < N; ++j) in >> M0[i][j];
 for(int i= 0; i < N; ++i)
  for(int j= 0; j < N; ++j) in >> M1[i][j];
 auto poly= det_of_first_degree_poly_mat(M0, M1);
 for(int i= 0; i <= N; ++i) out << poly[i] << '\n';
 return 0;
}
