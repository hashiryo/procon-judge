// max_right
#include <iostream>
#include <vector>
#include "neo/base/ds/range/SegmentTree.hpp"
#include "neo/base/ds/range/segtree/Min.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, Q;
 in >> N >> Q;
 vector<int> A(N);
 for(int i= 0; i < N; ++i) in >> A[i];
 SegmentTree<monoid::Max<int>> seg(A);
 while(Q--) {
  int t, a, b;
  in >> t >> a >> b, --a;
  if(t == 1) seg.set(a, b);
  else if(t == 2) out << seg.prod(a, b) << '\n';
  else out << seg.max_right(a, [&](int x) { return x < b; }) + 1 << '\n';
 }
 return 0;
}
