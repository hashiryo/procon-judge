// F_2 の線形方程式・カーネル (NeoLibrary の BitMatrix で書いた写し)
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/linalg/BitMatrix.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int R, C;
 cin >> R >> C;
 BitMatrix A(R * C, R * C);
 vector<int> b(R * C);
 for(int i= 0; i < R; i++)
  for(int j= 0, x; j < C; j++) cin >> x, b[i * C + j]= x;
 for(int i= 0; i < R; i++)
  for(int j= 0; j < C; j++)
   for(int di= -1; di <= 1; di++)
    for(int dj= -1; dj <= 1; dj++)
     if(di != 0 || dj != 0)
      for(int ni= i, nj= j; 0 <= ni && ni < R && 0 <= nj && nj < C; ni+= di, nj+= dj) A.set(i * C + j, ni * C + nj);
 if(A.solve(b)) cout << ZMod<1000000009>(2).pow(A.kernel().height()) << '\n';
 else cout << 0 << '\n';
 return 0;
}
