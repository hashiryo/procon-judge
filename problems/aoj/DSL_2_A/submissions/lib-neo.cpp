#include <iostream>
#include "neo/base/ds/range/SegmentTree.hpp"
#include "neo/base/ds/range/segtree/Min.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int n, q;
 cin >> n >> q;
 SegmentTree<monoid::Min<int>> seg(n);
 while(q--) {
  int com, x, y;
  cin >> com >> x >> y;
  if(com) {
   cout << seg.prod(x, y + 1) << '\n';
  } else {
   seg.set(x, y);
  }
 }
 return 0;
}
