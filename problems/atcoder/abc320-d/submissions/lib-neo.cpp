// ポテンシャルUF
#include <iostream>
#include "neo/base/ds/set/PotentializedUnionFind.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, M;
 in >> N >> M;
 PotentializedUnionFind<long long> ufx(N), ufy(N);
 for(int i= 0; i < M; ++i) {
  int A, B, X, Y;
  in >> A >> B >> X >> Y, --A, --B;
  ufx.unite(B, A, X), ufy.unite(B, A, Y);
 }
 for(int i= 0; i < N; ++i) {
  if(ufx.same(0, i)) out << *ufx.diff(i, 0) << " " << *ufy.diff(i, 0) << '\n';
  else out << "undecidable" << '\n';
 }
 return 0;
}
