// ポテンシャルUF
#include <iostream>
#include "neo/base/ds/set/PotentializedUnionFind.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 for(int N, M; in >> N >> M && N;) {
  PotentializedUnionFind<int> uf(N);
  for(int i= 0; i < M; ++i) {
   char op;
   int a, b;
   in >> op >> a >> b, --a, --b;
   if(op == '!') {
    int w;
    in >> w;
    uf.unite(b, a, w);
   } else {
    if(uf.same(a, b)) out << *uf.diff(b, a) << '\n';
    else out << "UNKNOWN\n";
   }
  }
 }
 return 0;
}
