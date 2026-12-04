// max_right
#include <iostream>
#include <vector>
#include "neo/base/ds/range/SegmentTree.hpp"
#include "neo/base/ds/range/segtree/Min.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 int N, Q;
 cin >> N >> Q;
 vector<int> A(N);
 for(int i= 0; i < N; ++i) cin >> A[i];
 SegmentTree<monoid::Max<int>> seg(A);
 while(Q--) {
  int t, a, b;
  cin >> t >> a >> b, --a;
  if(t == 1) seg.set(a, b);
  else if(t == 2) cout << seg.prod(a, b) << '\n';
  else cout << seg.max_right(a, [&](int x) { return x < b; }) + 1 << '\n';
 }
 return 0;
}
