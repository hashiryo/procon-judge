// 円形クエリ。neo の KdTree (neo/base/ds/kd/KdTree.hpp、8 分の木、葉 16 点) で、円に入る点を数える。
// lib.cpp (今の Library の KDTree::prod_ball) と書き比べる。
#include <algorithm>
#include <array>
#include <iostream>
#include <vector>
#include "neo/base/ds/kd/KdTree.hpp"
using namespace std;

signed main() {
  cin.tie(0);
  ios::sync_with_stdio(0);
  for (int AN, BN, R; cin >> AN >> BN >> R && AN;) {
    vector<int> ax(AN), ay(AN), bx(BN), by(BN), bid(BN);
    for (int i = 0; i < AN; ++i) cin >> ax[i] >> ay[i];
    for (int i = 0; i < BN; ++i) cin >> bx[i] >> by[i], bid[i] = i;
    vector<array<int, 2>> pt(BN);
    for (int i = 0; i < BN; ++i) pt[i] = {bx[i], by[i]};
    KdTree<int, 2> kd(pt, bid);
    long long ans = 0;
    const long long r2 = (long long)R * 4 * R * 4;
    for (int i = 0; i < AN; ++i) ans += kd.count_ball({ax[i], ay[i]}, r2);
    cout << ans << '\n';
  }
  return 0;
}
