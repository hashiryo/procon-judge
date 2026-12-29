// 正方形の加算と点の取得。点の集合 (クエリの点) に長方形の加算を積み、点の値を読む。8 分の KD 木 (_shared/kd/Kd8.hpp) で解く。
// kd-w8.cpp の葉を 16 点にした版。
#include <array>
#include <iostream>
#include <vector>
#include "_shared/kd/Kd8.hpp"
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
  Kd8<int, 2, Add, 16> kd(pt, init);
  for (auto [a, b, D, C] : sq) kd.apply({a, b}, {a + D + 1, b + D + 1}, C);
  for (int i = 0; i < Q; ++i) cout << kd.get(i) << '\n';
  return 0;
}
