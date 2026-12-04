// https://yukicoder.me/problems/no/803
// F_2 の線形方程式とカーネル (NeoLibrary の BitMatrix で書いた写し)
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/linalg/BitMatrix.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N, M, X;
 cin >> N >> M >> X;
 BitMatrix A(30 + M, N);
 vector<int> b(30 + M);
 for(int i= 0; i < 30; i++) b[i]= (X >> i) & 1;
 for(int j= 0; j < N; j++) {
  int a;
  cin >> a;
  for(int i= 0; i < 30; i++) A.set(i, j, (a >> i) & 1);
 }
 for(int i= 0; i < M; i++) {
  int l, r, x;
  cin >> x >> l >> r, b[30 + i]= x;
  for(int j= l - 1; j <= r - 1; j++) A.set(30 + i, j);
 }
 if(A.solve(b)) cout << ZMod<1000000007>(2).pow(A.kernel().height()) << '\n';
 else cout << 0 << '\n';
 return 0;
}
