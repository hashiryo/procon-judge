#include <iostream>
#include <vector>
#include <array>

// kdt, sqrtdc だと TLE

#include "neo/base/ds/2d/SegTree2D.hpp"
using namespace std;
struct RSQ {
 using T= pair<int, long long>;
 static T ti() { return {0, 0}; }
 static T op(const T& l, const T& r) { return {l.first + r.first, l.second + r.second}; }
};
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int N, Q;
 cin >> N >> Q;
 vector<int> xc, yc;
 vector<pair<int, long long>> val;
 for(int i= 0; i < N; ++i) {
  int A;
  cin >> A;
  xc.push_back(i), yc.push_back(A), val.push_back({1, A});
 }
 SegTree2D<RSQ> seg(xc, yc, val);
 while(Q--) {
  int L, R, X;
  cin >> L >> R >> X, --L;
  auto [cnt, sum]= seg.prod(L, 0, R, X);
  cout << sum + (long long)(R - L - cnt) * X << '\n';
 }
 return 0;
}
