#include <iostream>
#include <vector>
#include <array>

// kdt, sqrtdc だと TLE

#include "neo/base/ds/2d/PointSegmentTree2D.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
struct RSQ {
 using T= pair<int, long long>;
 static T ti() { return {0, 0}; }
 static T op(const T& l, const T& r) { return {l.first + r.first, l.second + r.second}; }
};
signed main() {
 int N, Q;
 in >> N >> Q;
 vector<int> xc, yc;
 vector<pair<int, long long>> val;
 for(int i= 0; i < N; ++i) {
  int A;
  in >> A;
  xc.push_back(i), yc.push_back(A), val.push_back({1, A});
 }
 PointSegmentTree2D<RSQ> seg(xc, yc, val);
 while(Q--) {
  int L, R, X;
  in >> L >> R >> X, --L;
  auto [cnt, sum]= seg.prod(L, 0, R, X);
  out << sum + (long long)(R - L - cnt) * X << '\n';
 }
 return 0;
}
