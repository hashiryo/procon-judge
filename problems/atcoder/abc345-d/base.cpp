// https://atcoder.jp/contests/abc345/tasks/abc345_d (ABC 345 D「Tiling」)
//
// 提出は次を実装する。
//   bool solve(int H, int W, const vector<pair<int, int>> &tiles);
//
// H 行 W 列の盤と N 枚のタイル (tiles[i] = {A_i, B_i}) を受け、使わないタイルがあってもよいので、
// 回転して置くことで全てのマスをちょうど 1 枚ずつ覆えるなら true を返す。
// 1 <= N <= 7、1 <= H, W <= 10、1 <= A_i, B_i <= 10。テストデータは自作 (AtCoder は公開していない)
// の 20 ケース。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int N, H, W;
  must_scan(scanf("%d %d %d", &N, &H, &W), 3);
  vector<pair<int, int>> tiles(N);
  for (auto &[a, b] : tiles) must_scan(scanf("%d %d", &a, &b), 2);

  auto t0 = chrono::steady_clock::now();
  const bool ans = solve(H, W, tiles);
  auto t1 = chrono::steady_clock::now();

  puts(ans ? "Yes" : "No");
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
