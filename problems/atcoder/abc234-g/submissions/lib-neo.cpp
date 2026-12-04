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
 CartesianTree ct1(A), ct2(A, false);
 SegmentTree<monoid::AddSum<Mint>> dp(N + 1);
 dp.apply(0, 1, 1);
 for(int i= 0; i < N; ++i) {
  auto [l1, r1]= ct1.range(i);
  dp.apply(i + 1, r1 + 1, -dp.prod(l1, i + 1) * A[i]);
  auto [l2, r2]= ct2.range(i);
  dp.apply(i + 1, r2 + 1, dp.prod(l2, i + 1) * A[i]);
 }
 cout << dp.get(N) << '\n';
 return 0;
}
