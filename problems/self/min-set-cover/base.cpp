// 最小集合被覆 (自作、速さの測定用)。
//
// 提出は次を実装する。
//   std::optional<std::vector<int>> solve(int m, const std::vector<std::vector<int>> &sets);
//
// 要素は [0, m) の番号で、sets[i] は集合 i が覆う要素の番号の列 (同じ集合の中に同じ要素は 2 回出ない)。
// すべての要素を覆う集合の選び方のうち、選ぶ集合の数が最小のものを返す。覆えないときは std::nullopt。
// 選び方の順番は問わない。ハーネスは返された選び方を確かめ (番号の範囲、重複がないこと、すべての要素を
// 覆うこと)、正しければ集合の数を、覆えないなら -1 を、選び方が正しくないなら invalid を出力する。
//
// 1 つの入力の形は
//   m R
//   k_0 e_{0,0} ... e_{0,k_0-1}
//   ...
// で、0 <= m <= 500、0 <= R <= 2000、k_i の和 <= 20000。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int m, R;
  must_scan(scanf("%d %d", &m, &R), 2);
  vector<vector<int>> sets(R);
  for (int i = 0; i < R; ++i) {
    int k;
    must_scan(scanf("%d", &k), 1);
    sets[i].resize(k);
    for (int j = 0; j < k; ++j) must_scan(scanf("%d", &sets[i][j]), 1);
  }

  auto t0 = chrono::steady_clock::now();
  auto res = solve(m, sets);
  auto t1 = chrono::steady_clock::now();

  string out;
  if (!res) {
    out = "-1\n";
  } else {
    vector<char> seen(R, 0), covered(m, 0);
    bool ok = true;
    for (int s : *res) {
      if (s < 0 || s >= R || seen[s]) {
        ok = false;
        break;
      }
      seen[s] = 1;
      for (int e : sets[s]) covered[e] = 1;
    }
    if (ok)
      for (int e = 0; e < m; ++e)
        if (!covered[e]) ok = false;
    out = ok ? to_string(res->size()) + "\n" : "invalid\n";
  }
  fputs(out.c_str(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
