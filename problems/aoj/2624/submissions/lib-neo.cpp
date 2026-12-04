// F_2 の行列累乗と線形方程式 (NeoLibrary の BitMatrix で書いた写し)
#include <iostream>
#include <vector>
#include "neo/base/core/linalg/BitMatrix.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N;
 cin >> N;
 BitMatrix A(N, N);
 for(int i= 0; i < N; i++)
  for(int j= 0, x; j < N; j++) cin >> x, A.set(i, j, x);
 vector<int> v(N);
 for(int i= 0, x; i < N; i++) cin >> x, v[i]= x;
 int T;
 cin >> T;
 BitMatrix B= A.pow(T);
 auto c= B.solve(v);
 if(!c) cout << "none" << '\n';
 else if(B.kernel().height()) cout << "ambiguous" << '\n';
 else
  for(int i= 0; i < N; i++) cout << (*c)[i] << " \n"[i == N - 1];
 return 0;
}
