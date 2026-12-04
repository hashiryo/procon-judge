#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/ds/range/segtree/AddSum.hpp"
#include "neo/base/ds/tree/CartesianTree.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 using Mint= ZMod<998244353>;
 int N;
 cin >> N;
 vector<int> A(N);
 for(int i= 0; i < N; ++i) cin >> A[i];
 CartesianTree ct(A);
 using Seg= SegmentTree<monoid::AddSum<Mint>>;
 Seg dp[2]= {Seg(N + 1), Seg(N + 1)};
 dp[0].apply(0, 1, 1);
 for(int i= 0; i < N; ++i) {
  auto [l, r]= ct.range(i);
  for(int b= 0; b < 2; ++b) dp[!b].apply(i + 1, r + 1, dp[b].prod(l, i + 1) * A[i]);
 }
 bool b= N & 1;
 cout << dp[b].get(N) - dp[!b].get(N) << '\n';
 return 0;
}
