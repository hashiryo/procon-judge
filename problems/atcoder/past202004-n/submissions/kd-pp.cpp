// 正方形の加算と点の取得。点の集合 (クエリの点) に長方形の加算を積み、点の値を読む KD 木 (8 分の木、葉 16 点)
// (neo/base/ds/kd/KdTree.hpp) で解く。lib.cpp (今の Library の KDTree の双対) と書き比べる。
#include <array>
#include <iostream>
#include <vector>
#include "neo/base/ds/kd/KdTree.hpp"
using namespace std;

struct Add {
  using T = long long;
  using E = long long;
  static void mp(T &v, E e) { v += e; }
  static void cp(E &a, E b) { a += b; }
};

signed main() {
  cin.tie(0);
  ios::sync_with_stdio(false);
  int N, Q;
  cin >> N >> Q;
  vector<array<int, 4>> sq(N);
  for (auto &e : sq) cin >> e[0] >> e[1] >> e[2] >> e[3];
  vector<array<int, 2>> pt(Q);
  for (int i = 0; i < Q; ++i) cin >> pt[i][0] >> pt[i][1];
  vector<long long> init(Q, 0);
  KdTree<int, 2, Add> kd(pt, init);
  for (auto [a, b, D, C] : sq) kd.apply({a, b}, {a + D + 1, b + D + 1}, C);
  for (int i = 0; i < Q; ++i) cout << kd.get(i) << '\n';
  return 0;
}
