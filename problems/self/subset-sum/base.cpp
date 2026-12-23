// 部分和と、その選び方 (自作、速さの測定用)。
//
// 提出は次を実装する。
//   vector<vector<int>> solve(const vector<int>& a, const vector<int>& xs);
// xs の値ごとに、和がその値になる a の添字 (0 始まり、重なり無し) の列を返す。作れないときは、-1 だけを入れた列を返す。0 には空の列を返す。
// ハーネスは、solve を 1 回呼ぶ所だけを測る。返った列を確かめて、作れるなら 1、作れないなら 0、まちがっていれば NG を 1 行ずつ出す。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n, q;
  must_scan(scanf("%d %d", &n, &q), 2);
  vector<int> a(n), xs(q);
  for (int& x : a) must_scan(scanf("%d", &x), 1);
  for (int& x : xs) must_scan(scanf("%d", &x), 1);

  const auto t0 = chrono::steady_clock::now();
  const vector<vector<int>> picks = solve(a, xs);
  const auto t1 = chrono::steady_clock::now();

  vector<int> seen(n, -1);
  for (int j = 0; j < q; ++j) {
    if (int(picks.size()) != q) return puts("NG: 列の数がちがう"), 0;
    const auto& p = picks[j];
    if (p.size() == 1 && p[0] == -1) {
      puts("0");
      continue;
    }
    long long sum = 0;
    bool ok = true;
    for (int i : p) ok = ok && 0 <= i && i < n && seen[i] != j, ok ? (seen[i] = j, sum += a[i]) : 0;
    puts(ok && sum == xs[j] ? "1" : "NG");
  }
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
