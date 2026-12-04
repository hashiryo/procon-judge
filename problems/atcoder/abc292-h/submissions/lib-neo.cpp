// https://atcoder.jp/contests/abc292/tasks/abc292_h
// max_right
#include <iostream>
#include <iomanip>
#include <vector>
#include "neo/base/ds/range/SegmentTree.hpp"
#include "neo/base/ds/range/segtree/AddMin.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(false);
 cout << fixed << setprecision(20);
 int N, B, Q;
 cin >> N >> B >> Q;
 vector<int> a(N);
 for(int i= 0; i < N; ++i) cin >> a[i];
 vector<long long> sum(N);
 sum[0]= a[0] - B;
 for(int i= 1; i < N; ++i) sum[i]= sum[i - 1] + a[i] - B;
 SegmentTree<monoid::AddMax<long long>> seg(sum);
 while(Q--) {
  int c, x;
  cin >> c >> x, --c;
  int d= x - a[c];
  a[c]= x;
  seg.apply(c, N, d);
  int s= seg.max_right(0, [&](long long x) { return x < 0; });
  if(s == N) s= N - 1;
  cout << (double)(seg[s] + (long long)B * (s + 1)) / (s + 1) << '\n';
 }
 return 0;
}
