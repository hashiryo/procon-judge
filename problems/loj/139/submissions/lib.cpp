// 今の Library の HeavyLightDecomposition と BinaryIndexedTree_RangeAdd で解くもの。今の根での部分木は、根の向きの子の部分木を
// 木の全体から除いて求める。
#include <iostream>
#include <vector>
#include "mylib/data_structure/BinaryIndexedTree_RangeAdd.hpp"
#include "mylib/graph/HeavyLightDecomposition.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int n;
 cin >> n;
 vector<long long> a(n);
 for(auto& x: a) cin >> x;
 Graph g(n, n - 1);
 for(int v= 1, p; v < n; ++v) cin >> p, g[v - 1]= {p - 1, v};
 HeavyLightDecomposition t(g, 0);
 BinaryIndexedTree_RangeAdd<long long> bit(n);
 for(int v= 0, i; v < n; ++v) i= t.to_seq(v), bit.add_range(i, i + 1, a[v]);
 int m, root= 0;
 cin >> m;
 while(m--) {
  int op, u, v;
  long long k;
  cin >> op >> u, --u;
  // 今の根での u の部分木の区間 [l, r) ごとに f(l, r) を呼ぶ
  auto subtree= [&](auto f) {
   if(u == root) return f(0, n);
   if(!t.in_subtree(root, u)) {
    auto [l, r]= t.subtree(u);
    return f(l, r);
   }
   auto [l, r]= t.subtree(t.jump(u, root, 1));
   f(0, l), f(r, n);
  };
  if(op == 1) root= u;
  else if(op == 2) {
   cin >> v >> k, --v;
   for(auto [l, r]: t.path(u, v)) l < r ? bit.add_range(l, r + 1, k) : bit.add_range(r, l + 1, k);
  } else if(op == 3) {
   cin >> k;
   subtree([&](int l, int r) { bit.add_range(l, r, k); });
  } else if(op == 4) {
   cin >> v, --v;
   long long s= 0;
   for(auto [l, r]: t.path(u, v)) s+= l < r ? bit.sum(l, r + 1) : bit.sum(r, l + 1);
   cout << s << '\n';
  } else {
   long long s= 0;
   subtree([&](int l, int r) { s+= bit.sum(l, r); });
   cout << s << '\n';
  }
 }
}
