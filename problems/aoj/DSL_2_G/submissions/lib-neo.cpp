#include <iostream>
#include "neo/base/ds/range/SegmentTree.hpp"
#include "neo/base/ds/range/segtree/AddSum.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N, Q;
 cin >> N >> Q;
 SegmentTree<monoid::AddSum<long long>> seg(N);
 while(Q--) {
  int op, s, t;
  cin >> op >> s >> t;
  --s;
  if(op) cout << seg.prod(s, t) << '\n';
  else {
   long long x;
   cin >> x;
   seg.apply(s, t, x);
  }
 }
 return 0;
}
