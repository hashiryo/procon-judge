// NeoLibrary の TopTree だけで解くもの。道と部分木の両方の加算と和を持ち、apply_subtree(v, r, x) と prod_subtree(v, r) は、r を根と
// したときの v の部分木を扱う (r は v の隣でなくてもよい)。
#include <vector>
#include "neo/base/core/algebra/monoid/AddSum.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/tree/TopTree.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n;
 in >> n;
 vector<long long> a(n);
 for(auto& x: a) in >> x;
 TopTree<monoid::AddSum<long long>> t(a);
 for(int v= 1, p; v < n; ++v) in >> p, t.link(v, p - 1);
 int m, root= 0;
 in >> m;
 while(m--) {
  int op, u, v;
  long long k;
  in >> op >> u, --u;
  if(op == 1) root= u;
  else if(op == 2) in >> v >> k, t.apply_path(u, v - 1, k);
  else if(op == 3) in >> k, t.apply_subtree(u, root, k);
  else if(op == 4) in >> v, out << t.prod_path(u, v - 1) << '\n';
  else out << t.prod_subtree(u, root) << '\n';
 }
}
