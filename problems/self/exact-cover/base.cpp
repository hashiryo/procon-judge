// exact cover (自作、主の列と従の列、覆い方の数、速さの測定用)。
//
// 提出は次を実装する。
//   long long solve(int primary, int secondary, const vector<vector<int>> &rows);
//
// 列は [0, primary) が主の列 (ちょうど 1 回覆う)、[primary, primary + secondary) が従の列
// (高々 1 回覆う)。rows[i] は行 i が覆う列の番号の列 (同じ列は 2 回出ない)。主の列を 1 つも
// 覆わない行 (空の行、従の列だけを覆う行) は選ばない。覆い方 (行の集合) の数を返す。
//
// 1 つの入力の形は
//   primary secondary R
//   k_0 c_{0,0} ... c_{0,k_0-1}
//   ...
// で、0 <= primary <= 400、0 <= secondary <= 100、0 <= R <= 2000、k_i の和 <= 10000。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int primary, secondary, R;
  must_scan(scanf("%d %d %d", &primary, &secondary, &R), 3);
  vector<vector<int>> rows(R);
  for (int i = 0; i < R; ++i) {
    int k;
    must_scan(scanf("%d", &k), 1);
    rows[i].resize(k);
    for (int j = 0; j < k; ++j) must_scan(scanf("%d", &rows[i][j]), 1);
  }

  auto t0 = chrono::steady_clock::now();
  const long long ans = solve(primary, secondary, rows);
  auto t1 = chrono::steady_clock::now();

  printf("%lld\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
