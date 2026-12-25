// lib.cpp の UnionFind_Potentialized を NeoLibrary の PotentializedUnionFind に替えたもの (unite は矛盾のとき 2 を返す)。
#include <iostream>
#include "neo/base/ds/set/PotentializedUnionFind.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
struct Xor {
 using T= unsigned;
 static T ti() { return 0; }
 static T op(T a, T b) { return a ^ b; }
 static T inv(T a) { return a; }
};
signed main() {
 int N, M;
 in >> N >> M;
 PotentializedUnionFind<Xor> uf(N);
 bool ok= true;
 for(int i= 0; i < M; ++i) {
  int a, b;
  unsigned y;
  in >> a >> b >> y;
  --a, --b;
  if(uf.unite(a, b, y) == 2) ok= false;
 }
 if(!ok) {
  out << -1 << '\n';
 } else {
  for(int i= 0; i < N; ++i) out << uf.potential(i) << '\n';
 }
 return 0;
}
