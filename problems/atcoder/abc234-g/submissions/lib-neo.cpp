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
 CartesianTree ct1(A), ct2(A, false);
 SegmentTree<monoid::AddSum<Mint>> dp(N + 1);
 dp.apply(0, 1, 1);
 for(int i= 0; i < N; ++i) {
  auto [l1, r1]= ct1.range(i);
  dp.apply(i + 1, r1 + 1, -dp.prod(l1, i + 1) * A[i]);
  auto [l2, r2]= ct2.range(i);
  dp.apply(i + 1, r2 + 1, dp.prod(l2, i + 1) * A[i]);
 }
 out << dp.get(N) << '\n';
 return 0;
}
