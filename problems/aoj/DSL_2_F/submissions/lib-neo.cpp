#include <iostream>
#include "neo/base/ds/range/SegmentTree.hpp"
#include "neo/base/ds/range/segtree/assign.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int n, q;
 cin >> n >> q;
 SegmentTree<monoid::AssignMin<int>> seg(n);
 while(q--) {
  int com, s, t;
  cin >> com >> s >> t;
  if(com) {
   cout << seg.prod(s, t + 1) << '\n';
  } else {
   int x;
   cin >> x;
   seg.apply(s, t + 1, x);
  }
 }
 return 0;
}
