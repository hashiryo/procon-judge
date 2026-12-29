// 比べる相手。NeoLibrary の 2026-12-30 までの KdTree (_shared/old-neo/KdTree.hpp に写し) を使う。
// Range Search (kD Tree)。長方形に入る点の番号を列挙する。
#include <algorithm>
#include <array>
#include <iostream>
#include <vector>
#include "_shared/old-neo/KdTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;

// 点の値は点の番号。積は使わないが、monoid を受けるので大きい方を返す。
struct IdxMon {
 using T= int;
 static T ti() { return -1; }
 static T op(T a, T b) { return a > b ? a : b; }
};

signed main() {
 int n;
 in >> n;
 vector<array<int, 2>> pt(n);
 vector<int> v(n);
 for(int i= 0; i < n; ++i) in >> pt[i][0] >> pt[i][1], v[i]= i;
 old_neo::KdTree<int, 2, IdxMon> kdt(pt, v);
 int q;
 in >> q;
 while(q--) {
  int sx, tx, sy, ty;
  in >> sx >> tx >> sy >> ty;
  auto ans= kdt.enum_cuboid({sx, sy}, {tx + 1, ty + 1});
  sort(ans.begin(), ans.end());
  for(auto x: ans) out << x << '\n';
  out << '\n';
 }
 return 0;
}
