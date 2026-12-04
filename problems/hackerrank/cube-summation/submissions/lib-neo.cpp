#include <iostream>
#include <algorithm>
#include <set>
#include <vector>
#include <array>
#include <string>
#include "neo/base/ds/kd/KdTree.hpp"
// 3次元
using namespace std;
struct RSQ {
 using T= long long;
 static T ti() { return 0; }
 static T op(T l, T r) { return l + r; }
};
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int T;
 cin >> T;
 while(T--) {
  int n, m;
  cin >> n >> m;
  set<array<int, 3>> xyz;
  vector<array<int, 7>> query;
  while(m--) {
   string op;
   cin >> op;
   if(op[0] == 'U') {
    int x, y, z, w;
    cin >> x >> y >> z >> w;
    xyz.insert({x, y, z});
    query.push_back({0, x, y, z, w, 0, 0});
   } else {
    int x1, y1, z1, x2, y2, z2;
    cin >> x1 >> y1 >> z1 >> x2 >> y2 >> z2;
    query.push_back({1, x1, y1, z1, x2, y2, z2});
   }
  }
  vector<array<int, 3>> pt(xyz.begin(), xyz.end());
  vector<long long> val(pt.size(), 0);
  KdTree<int, 3, RSQ> kdt(pt, val);
  // 点は番号で受けるので、座標から番号を引く (pt は set から作ったので昇順)。
  auto index_of= [&](int x, int y, int z) {
   return (int)(lower_bound(pt.begin(), pt.end(), array<int, 3>{x, y, z}) - pt.begin());
  };
  for(auto& q: query) {
   if(q[0] == 0) {
    kdt.set(index_of(q[1], q[2], q[3]), q[4]);
   } else {
    cout << kdt.prod({q[1], q[2], q[3]}, {q[4] + 1, q[5] + 1, q[6] + 1}) << '\n';
   }
  }
 }
 return 0;
}
