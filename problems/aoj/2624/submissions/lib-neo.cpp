// F_2 の行列累乗と線形方程式 (NeoLibrary の BitMatrix で書いた写し)
#include <iostream>
#include <vector>
#include "neo/base/core/linalg/BitMatrix.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 BitMatrix A(N, N);
 for(int i= 0; i < N; i++)
  for(int j= 0, x; j < N; j++) in >> x, A.set(i, j, x);
 vector<int> v(N);
 for(int i= 0, x; i < N; i++) in >> x, v[i]= x;
 int T;
 in >> T;
 BitMatrix B= A.pow(T);
 auto c= B.solve(v);
 if(!c) out << "none" << '\n';
 else if(B.kernel().height()) out << "ambiguous" << '\n';
 else
  for(int i= 0; i < N; i++) out << (*c)[i] << " \n"[i == N - 1];
 return 0;
}
