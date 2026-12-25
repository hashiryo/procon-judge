#include <iostream>
#include "neo/algo/optimize/slope/PiecewiseLinearConvex.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<int> A(N + 1);
 for(int i= 0; i <= N; ++i) in >> A[i];
 vector<vector<int>> tree(N + 1);
 for(int i= 0; i < N; ++i) {
  int u, v;
  in >> u >> v;
  tree[u].push_back(v);
  tree[v].push_back(u);
 }
 PiecewiseLinearConvex<int> f;
 vector<long long> ans(N + 1);
 auto dfs= [&](auto&& dfs, int v, int p, int d, int mn, int mx) -> void {
  if(d < 2) ans[v]= -1;
  else if(mn == mx) {
   ans[v]= 1;
  } else {
   f.add_abs(1, mn);
   ans[v]= f.min().value();
   f.subtract_abs(1, mn);
   f.add_abs(1, mx);
   ans[v]= min(ans[v], f.min().value());
   f.subtract_abs(1, mx);
  }
  for(int u: tree[v]) {
   if(u == p) continue;
   int mn_= mn, mx_= mx;
   int md_= A[u];
   if(md_ < mn_) swap(md_, mn_);
   else if(md_ > mx_) swap(md_, mx_);
   f.add_abs(1, md_);
   dfs(dfs, u, v, d + 1, mn_, mx_);
   f.subtract_abs(1, md_);
  }
 };
 for(int u: tree[0]) {
  auto [mn, mx]= minmax(A[u], A[0]);
  dfs(dfs, u, 0, 1, mn, mx);
 }
 for(int i= 1; i <= N; ++i) out << ans[i] << '\n';
 return 0;
}
