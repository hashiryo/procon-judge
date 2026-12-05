// 自作の問題。ヤング図形の形 (行の長さの列) から標準ヤング盤の個数を求める時間を、形の列で測る。
// 部品は NeoLibrary の neo/algo/count/comb/hook_length_formula.hpp。
//
// 提出は次を実装する。
//   unsigned run(const vector<int>& rows);  // rows は広義単調減少 (行の長さ、0 も可)。f^λ mod 998244353
//
// 1 行目はブロックの数 T。ブロックごとに k (行の数) と、行の長さ r1 ... rk (広義単調減少)。
// すべてのブロックの run の時間を足す。答えは 1 行 1 個。
#include "pj.hpp"
#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  vector<vector<int>> rows(t);
  for (auto &r : rows) {
    int k;
    must_scan(scanf("%d", &k), 1);
    r.resize(k);
    for (auto &x : r) must_scan(scanf("%d", &x), 1);
  }

  vector<unsigned> ans(t);
  long long ns = 0;
  for (int i = 0; i < t; ++i) {
    auto t0 = chrono::steady_clock::now();
    ans[i] = run(rows[i]);
    auto t1 = chrono::steady_clock::now();
    ns += chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count();
  }

  print_all(ans);
  report_metrics(ns);
}
