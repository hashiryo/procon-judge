#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/ds/range/segtree/AddSum.hpp"
#include "neo/base/ds/tree/CartesianTree.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<998244353>;
 int N;
 in >> N;
 vector<int> A(N);
 for(int i= 0; i < N; ++i) in >> A[i];
 CartesianTree ct(A);
 using Seg= SegmentTree<monoid::AddSum<Mint>>;
 Seg dp[2]= {Seg(N + 1), Seg(N + 1)};
 dp[0].apply(0, 1, 1);
 for(int i= 0; i < N; ++i) {
  auto [l, r]= ct.range(i);
  for(int b= 0; b < 2; ++b) dp[!b].apply(i + 1, r + 1, dp[b].prod(l, i + 1) * A[i]);
 }
 bool b= N & 1;
 out << dp[b].get(N) - dp[!b].get(N) << '\n';
 return 0;
}
