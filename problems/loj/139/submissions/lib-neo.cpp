// NeoLibrary の Tree と、区間加算と区間和の SegmentTree で解くもの。今の根での部分木は、Tree::subtree(v, root) が
// 位置の区間 1 つか 2 つで返す。
#include <vector>
#include "neo/base/core/algebra/monoid/AddSum.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/range/SegmentTree.hpp"
#include "neo/base/ds/range/segtree/AddSum.hpp"
#include "neo/base/ds/tree/Tree.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n;
 in >> n;
 vector<long long> a(n), b(n);
 for(auto& x: a) in >> x;
 vector<int> par(n, -1);
 for(int v= 1; v < n; ++v) in >> par[v], --par[v];
 const Tree t(par);
 for(int v= 0; v < n; ++v) b[t.to_seq(v)]= a[v];
 SegmentTree<monoid::AddSum<long long>> seg(b);
 int m, root= 0;
 in >> m;
 while(m--) {
  int op, u, v;
  long long k;
  in >> op >> u, --u;
  if(op == 1) root= u;
  else if(op == 2) {
   in >> v >> k, --v;
   t.path(u, v, [&](int l, int r) { l < r ? seg.apply(l, r + 1, k) : seg.apply(r, l + 1, k); });
  } else if(op == 3) {
   in >> k;
   for(auto [l, r]: t.subtree(u, root)) seg.apply(l, r, k);
  } else if(op == 4) {
   in >> v, --v;
   long long s= 0;
   t.path(u, v, [&](int l, int r) { s+= l < r ? seg.prod(l, r + 1) : seg.prod(r, l + 1); });
   out << s << '\n';
  } else {
   long long s= 0;
   for(auto [l, r]: t.subtree(u, root)) s+= seg.prod(l, r);
   out << s << '\n';
  }
 }
}
