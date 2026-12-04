#include <iostream>
#include <vector>
#include "neo/base/core/util/compress.hpp"
#include "neo/base/ds/range/Fenwick.hpp"
#include "neo/base/ds/range/segtree/Sum.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N, K;
 cin >> N >> K;
 long long A[N];
 for(int i= 0; i < N; i++) cin >> A[i];
 vector<long long> vec(A, A + N);
 auto xs= compress(vec);
 Fenwick<monoid::Sum<int>> bit1(xs.size());
 Fenwick<monoid::Sum<long long>> bit2(xs.size());
 long long sum= 0;
 auto add= [&](int i, int s) {
  int idx= vec[i];
  bit1.add(idx, s), bit2.add(idx, s * A[i]), sum+= s * A[i];
 };
 long long ans= 1ll << 60;
 for(int i= 0; i < N; i++) {
  add(i, 1);
  if(i >= K - 1) {
   int med= bit1.max_right([&](int v) { return v <= K / 2; });
   int lcnt= bit1.prod(med), hcnt= K - lcnt;
   long long lsum= bit2.prod(med), hsum= sum - lsum;
   long long low= lcnt * xs[med] - lsum;
   long long high= hsum - hcnt * xs[med];
   ans= min(ans, low + high);
   add(i - K + 1, -1);
  }
 }
 cout << ans << "\n";
 return 0;
}
