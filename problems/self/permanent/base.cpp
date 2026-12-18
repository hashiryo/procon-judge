// パーマネント (自作、mod 998244353、n <= 20、速さの測定用)。
//
// 提出は次を実装する。
//   int solve(int n, const vector<vector<int>> &a);
//
// a は n 行 n 列の行列で、0 <= a[i][j] < 998244353。パーマネント
// sum_{σ} prod_i a[i][σ(i)] を mod 998244353 で返す。n = 0 のときは 1。
//
// 1 つの入力の形は
//   K
//   n_1
//   a_1 (n_1 行 n_1 列)
//   ...
// で、1 <= K <= 4、0 <= n_i <= 20、sum n_i <= 60。ハーネスは K 個の行列を順に solve に渡し、
// 1 行に 1 個ずつ答えを出す。n = 20 の行列を 3 個入れられるので、重いケースは素直な Ryser で
// 50 ms 以上かかる。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int K;
  must_scan(scanf("%d", &K), 1);
  vector<int> ns(K);
  vector<vector<vector<int>>> mats(K);
  for (int c = 0; c < K; ++c) {
    must_scan(scanf("%d", &ns[c]), 1);
    const int n = ns[c];
    mats[c].assign(n, vector<int>(n));
    for (int i = 0; i < n; ++i)
      for (int j = 0; j < n; ++j) must_scan(scanf("%d", &mats[c][i][j]), 1);
  }

  auto t0 = chrono::steady_clock::now();
  vector<int> ans(K);
  for (int c = 0; c < K; ++c) ans[c] = solve(ns[c], mats[c]);
  auto t1 = chrono::steady_clock::now();

  for (int c = 0; c < K; ++c) printf("%d\n", ans[c]);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
