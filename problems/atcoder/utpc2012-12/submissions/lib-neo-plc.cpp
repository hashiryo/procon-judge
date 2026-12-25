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
 vector<int> C(N);
 in >> C[0];
 vector<vector<int>> tree(N);
 for(int i= 1, P; i < N; i++) in >> P >> C[i], tree[--P].push_back(i);
 using PLC= PiecewiseLinearConvex<int>;
 auto dfs= [&](auto&& dfs, int v) -> PLC {
  PLC f;
  f.add_abs(1, C[v]);
  for(int u: tree[v]) {
   auto g= dfs(dfs, u);
   g.chmin_cum(), g.shift(1);
   f+= std::move(g);
  }
  return f;
 };
 out << dfs(dfs, 0).min().value() << '\n';
 return 0;
}
