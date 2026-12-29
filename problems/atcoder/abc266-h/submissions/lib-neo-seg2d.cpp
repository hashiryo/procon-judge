// https://atcoder.jp/contests/abc266/tasks/abc266_h
#include <iostream>
#include <map>
#include <vector>
#include <array>
#include <set>
#include "neo/base/ds/2d/PointSegmentTree2D.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
struct RMQ {
 using T= long long;
 static T ti() { return -(1ll << 60); }
 static T op(T l, T r) { return max(l, r); }
};
signed main() {
 int N;
 in >> N;
 vector<array<int, 4>> dat(N);
 for(int i= 0; i < N; ++i) in >> dat[i][0] >> dat[i][1] >> dat[i][2] >> dat[i][3];
 sort(dat.begin(), dat.end(), [&](auto& l, auto& r) { return l[2] == r[2] ? l[0] < r[0] : l[2] < r[2]; });
 set<array<long long, 2>> st1, st2;
 st1.insert({0, 0}), st2.insert({0, 0});
 for(int i= 0; i < N; ++i) {
  auto [t, x, y, a]= dat[i];
  st1.insert({x, x + y - t}), st2.insert({x, x - y + t});
 }
 // Neo の 2 次元セグメント木の座標は int。x + y - t と x - y + t は |.| <= 2 * 10^9 に収まる。
 vector<int> x1, y1, x2, y2;
 vector<long long> v1, v2;
 map<array<long long, 2>, int> i1, i2;
 for(auto& p: st1) i1[p]= x1.size(), x1.push_back((int)p[0]), y1.push_back((int)p[1]), v1.push_back(RMQ::ti());
 for(auto& p: st2) i2[p]= x2.size(), x2.push_back((int)p[0]), y2.push_back((int)p[1]), v2.push_back(RMQ::ti());
 v1[i1[{0, 0}]]= 0, v2[i2[{0, 0}]]= 0;
 PointSegmentTree2D<RMQ> seg1(x1, y1, v1), seg2(x2, y2, v2);
 long long ans= 0;
 static constexpr int INF= 2100000000;
 for(int i= 0; i < N; ++i) {
  auto [t, x, y, a]= dat[i];
  auto dp= max(seg1.prod(-INF, x + y - t, x + 1, INF), seg2.prod(x, -INF, INF, x - y + t + 1));
  if(dp < 0) continue;
  dp+= a;
  ans= max(ans, dp);
  seg1.mul(i1[{x, x + y - t}], dp), seg2.mul(i2[{x, x - y + t}], dp);
 }
 out << ans << '\n';
 return 0;
}
