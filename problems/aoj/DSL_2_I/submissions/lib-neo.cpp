// 遅延伝搬のverify
#include <iostream>
#include "neo/base/ds/range/DynamicSegmentTree.hpp"
#include "neo/base/ds/range/segtree/Assign.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int n, q;
 cin >> n >> q;
 DynamicSegmentTree<monoid::AssignSum<int>> seg(n);
 for(int i= 0; i < q; i++) {
  int op, s, t;
  cin >> op >> s >> t;
  if(op == 0) {
   int x;
   cin >> x;
   seg.apply(s, t + 1, x);
  } else {
   cout << seg.prod(s, t + 1) << '\n';
  }
 }
 return 0;
}
