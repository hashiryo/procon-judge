// 比べる相手。NeoLibrary の 2026-12-30 までの KdTree (_shared/old-neo/KdTree.hpp に写し) を使う。
// 円形クエリ。neo の KdTree (neo/base/ds/kd/KdTree.hpp) の prod_ball で、円に入る点の値を足す。
// lib.cpp (今の Library の KDTree::prod_ball) と書き比べる。
#include <array>
#include <iostream>
#include <vector>
#include "_shared/old-neo/KdTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
struct RSQ {
 using T= int;
 static T ti() { return 0; }
 static T op(T l, T r) { return l + r; }
};
signed main() {
 for(int AN, BN, R; in >> AN >> BN >> R && AN;) {
  vector<array<int, 2>> A(AN), B(BN);
  for(int i= 0; i < AN; ++i) in >> A[i][0] >> A[i][1];
  for(int i= 0; i < BN; ++i) in >> B[i][0] >> B[i][1];
  old_neo::KdTree<int, 2, RSQ> kdt(B, vector<int>(BN, 1));
  const long long r4= 4LL * R, r2= r4 * r4;
  long long ans= 0;
  for(auto [x, y]: A) ans+= kdt.prod_ball({x, y}, r2);
  out << ans << '\n';
 }
 return 0;
}
