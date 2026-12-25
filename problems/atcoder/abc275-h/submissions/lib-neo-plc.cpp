// https://atcoder.jp/contests/abc275/tasks/abc275_h
#include <iostream>
#include <vector>
#include "neo/algo/optimize/slope/PiecewiseLinearConvex.hpp"
#include "neo/base/ds/tree/CartesianTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<int> A(N), B(N);
 for(int i= 0; i < N; ++i) in >> A[i];
 for(int i= 0; i < N; ++i) in >> B[i];
 CartesianTree ct(B, false);
 int root= ct.root();
 using PLC= PiecewiseLinearConvex<int>;
 auto dfs= [&](auto&& dfs, int v) -> PLC {
  PLC f;
  for(int u: ct.children(v))
   if(u != -1) f+= dfs(dfs, u);
  f.add_linear(B[v]);
  f.add_inf(false, A[v]);
  f.chmin_cum(true);
  f.add_linear(-B[v]);
  return f;
 };
 out << dfs(dfs, root)(0).value() << '\n';
 return 0;
}
