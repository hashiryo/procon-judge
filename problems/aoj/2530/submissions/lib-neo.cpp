// F_2 の線形方程式・カーネル (NeoLibrary の BitMatrix で書いた写し)
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/linalg/BitMatrix.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int R, C;
 in >> R >> C;
 BitMatrix A(R * C, R * C);
 vector<int> b(R * C);
 for(int i= 0; i < R; i++)
  for(int j= 0, x; j < C; j++) in >> x, b[i * C + j]= x;
 for(int i= 0; i < R; i++)
  for(int j= 0; j < C; j++)
   for(int di= -1; di <= 1; di++)
    for(int dj= -1; dj <= 1; dj++)
     if(di != 0 || dj != 0)
      for(int ni= i, nj= j; 0 <= ni && ni < R && 0 <= nj && nj < C; ni+= di, nj+= dj) A.set(i * C + j, ni * C + nj);
 if(A.solve(b)) out << ZMod<1000000009>(2).pow(A.kernel().height()) << '\n';
 else out << 0 << '\n';
 return 0;
}
