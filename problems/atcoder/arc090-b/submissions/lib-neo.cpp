// https://atcoder.jp/contests/arc090/tasks/arc090_b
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
 PotentializedUnionFind<long long> uf(N);
 bool isok= true;
 for(int i= 0; i < M; ++i) {
  int L, R, D;
  in >> L >> R >> D, --L, --R;
  isok&= uf.unite(L, R, D) != 2;
 }
 out << (isok ? "Yes" : "No") << '\n';
 return 0;
}
