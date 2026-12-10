// https://www.luogu.com.cn/problem/P10658 (BZOJ 2959 长跑)
//
// n 個の地点と m 個のイベント。最初、地点の間に道は無い。各地点にはカード機が a_i 台あり、
// イベントは次の 3 種類。
//   1 A B: A と B の間に道を 1 本足す (自己ループと多重辺もある)
//   2 A B: 地点 A のカード機の台数を B にする
//   3 A B: A から B へ、道の向きを好きに決めて歩いたときにカードを通せる回数の最大。
//          到達できなければ -1。同じ 2 辺連結成分の中はすべての地点を通れるので、A と B の間の
//          2 辺連結成分 (ブロック) の値 (カード機の台数の和) を道に沿って足した値になる
// 入力は n、m、a (n 個)、そのあとにイベント m 行。1 <= n <= 1.5e5、m <= 5n、a_i <= 1e4。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<long long> &a);
//     void link(int a, int b);                 // 道を 1 本足す
//     void set_value(int a, long long b);      // 地点 a の値を b にする
//     long long query(int a, int b);           // 到達不能なら -1
//   };
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  vector<long long> a(n);
  for (auto &x : a) must_scan(scanf("%lld", &x), 1);

  vector<array<long long, 3>> ops(m);
  for (auto &e : ops) {
    must_scan(scanf("%lld %lld %lld", &e[0], &e[1], &e[2]), 3);
    --e[1];
    if (e[0] != 2) --e[2];  // P = 2 の B は台数、それ以外は地点の番号
  }

  auto t0 = chrono::steady_clock::now();
  Solver s(n, a);
  vector<long long> ans;
  for (auto &e : ops) {
    if (e[0] == 1) s.link((int)e[1], (int)e[2]);
    else if (e[0] == 2) s.set_value((int)e[1], e[2]);
    else ans.push_back(s.query((int)e[1], (int)e[2]));
  }
  auto t1 = chrono::steady_clock::now();

  print_all(ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
