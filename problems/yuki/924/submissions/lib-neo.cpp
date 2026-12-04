#include <iostream>
#include <vector>
#include <array>

// kdt だと TLE

#include "neo/base/ds/2d/SegTree2D.hpp"
#include "neo/base/ds/range/WaveletMatrix.hpp"
using namespace std;
struct RSQ {
 using T= long long;
 static T ti() { return 0; }
 static T op(T a, T b) { return a + b; }
};
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N, Q;
 cin >> N >> Q;
 vector<int> A(N);
 vector<int> xc, yc;
 vector<long long> val;
 for(int i= 0; i < N; ++i) cin >> A[i], xc.push_back(i), yc.push_back(A[i]), val.push_back(A[i]);
 WaveletMatrix<int> wm(A);
 SegTree2D<RSQ> seg(xc, yc, val);
 for(int i= 0; i < Q; ++i) {
  int L, R;
  cin >> L >> R, --L;
  int k= (R - L - 1) / 2;
  long long u= wm.kth_smallest(L, R, k);
  long long ans= u * k - seg.prod(L, -1000000000, R, u);
  ans+= seg.prod(L, u, R, 1000000000) - u * (R - L - k);
  cout << ans << '\n';
 }
 return 0;
}
