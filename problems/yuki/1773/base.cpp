// https://yukicoder.me/problems/no/1773
//
// N 頂点の星の三つ組 (大三角) が M 個与えられる。大三角を選んで、その 3 辺を張ったグラフを作るとき、単純閉路が選んだ大三角そのもの (長さ 3) だけになる選び方のうち、大三角の数が最大のものを求める。多重辺も禁止なので、辺を共有する大三角は選べない (頂点の共有はよい)。
//
// 提出は次を実装する。
//   struct Solver {
//     Solver(int n, const vector<array<int, 3>> &tri);  // 計測区間の外。tri[i] = {u, v, w} で 0 <= u < v < w < n。
//     void run();          // ここだけ測る。
//     int answer() const;  // 選べる大三角の数の最大。
//   };
//
// 大三角 (u, v, w) を、辺 (u, v) と (v, w) の 2 本のベクトル e_u - e_v、e_v - e_w の組にする。3 本目の辺 e_w - e_u は 2 本の和なので、選んだ大三角の 3 辺が作るグラフの閉路が大三角だけなのは、2 本ずつのベクトルが線形独立なのと同じ。
// 辺を共有する 2 つの大三角は、2 本のベクトルの張る空間が 1 次元以上重なるので、独立にならない。
// よって答えは線形マトロイドのパリティの最大の組の数 (テストデータは yukicoder の公式のものを使う)。
#include "pj.hpp"
#include <algorithm>

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, m;
  must_scan(scanf("%d %d", &n, &m), 2);
  vector<array<int, 3>> tri(m);
  for (auto &t : tri) {
    int u, v, w;
    must_scan(scanf("%d %d %d", &u, &v, &w), 3);
    t = {u - 1, v - 1, w - 1};
  }

  Solver sol(n, tri);

  auto t0 = chrono::steady_clock::now();
  sol.run();
  auto t1 = chrono::steady_clock::now();

  const int ans = sol.answer();
  // 答えは大三角の数と、グラフの森の要素数 n - 1 を 2 で割ったものを超えない。範囲外なら invalid と出す。
  if (ans < 0 || ans > min(m, (n - 1) / 2)) printf("invalid: %d\n", ans);
  else printf("%d\n", ans);

  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
