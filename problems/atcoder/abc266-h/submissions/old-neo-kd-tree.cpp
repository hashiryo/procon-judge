// 比べる相手。NeoLibrary の 2026-12-30 までの KdTree (_shared/old-neo/KdTree.hpp に写し) を使う。
// https://atcoder.jp/contests/abc266/tasks/abc266_h
#include <iostream>
#include <map>
#include <vector>
#include <array>
#include <set>
#include "_shared/old-neo/KdTree.hpp"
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
 vector<array<long long, 2>> p1(st1.begin(), st1.end()), p2(st2.begin(), st2.end());
 map<array<long long, 2>, int> i1, i2;
 vector<long long> v1(p1.size(), RMQ::ti()), v2(p2.size(), RMQ::ti());
 for(int i= 0; i < (int)p1.size(); ++i) i1[p1[i]]= i;
 for(int i= 0; i < (int)p2.size(); ++i) i2[p2[i]]= i;
 v1[i1[{0, 0}]]= 0, v2[i2[{0, 0}]]= 0;
 old_neo::KdTree<long long, 2, RMQ> kdt1(p1, v1), kdt2(p2, v2);
 long long ans= 0;
 static constexpr long long INF= 1ll << 60;
 for(int i= 0; i < N; ++i) {
  auto [t, x, y, a]= dat[i];
  auto dp= max(kdt1.prod({-INF, x + y - t}, {x + 1, INF}), kdt2.prod({x, -INF}, {INF, x - y + t + 1}));
  if(dp < 0) continue;
  dp+= a;
  ans= max(ans, dp);
  kdt1.mul(i1[{x, x + y - t}], dp), kdt2.mul(i2[{x, x - y + t}], dp);
 }
 out << ans << '\n';
 return 0;
}
