// Range Search (kD Tree)。長方形に入る点の番号を列挙する。
#include <algorithm>
#include <array>
#include <iostream>
#include <vector>
#include "neo/base/ds/kd/KdTree.hpp"
using namespace std;

// 点の値は点の番号。積は使わないが、monoid を受けるので大きい方を返す。
struct IdxMon {
 using T= int;
 static T ti() { return -1; }
 static T op(T a, T b) { return a > b ? a : b; }
};

signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int n;
 cin >> n;
 vector<array<int, 2>> pt(n);
 vector<int> v(n);
 for(int i= 0; i < n; ++i) cin >> pt[i][0] >> pt[i][1], v[i]= i;
 KdTree<int, 2, IdxMon> kdt(pt, v);
 int q;
 cin >> q;
 while(q--) {
  int sx, tx, sy, ty;
  cin >> sx >> tx >> sy >> ty;
  auto ans= kdt.enum_cuboid({sx, sy}, {tx + 1, ty + 1});
  sort(ans.begin(), ans.end());
  for(auto x: ans) cout << x << '\n';
  cout << '\n';
 }
 return 0;
}
