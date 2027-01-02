// 区間の転倒数 (自作)。クエリを全クエリ先に渡して、オンラインの RangeInversions と
// オフラインの range_inversions を同じ入力で比べる。
//
// 提出は次を実装する。
//   vector<long long> run(const vector<int> &a, const vector<pair<int, int>> &qs);
// qs[i] = {l, r} なら、戻り値の i 番目は l <= i < j < r かつ a[i] > a[j] の組の数。
#include <utility>
#include "pj.hpp"
#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP
signed main() {
  int n, q;
  must_scan(scanf("%d %d", &n, &q), 2);
  vector<int> a(n);
  for (int i = 0; i < n; ++i) must_scan(scanf("%d", &a[i]), 1);
  vector<pair<int, int>> qs(q);
  for (int i = 0; i < q; ++i) must_scan(scanf("%d %d", &qs[i].first, &qs[i].second), 2);
  auto t0 = chrono::steady_clock::now();
  const vector<long long> ans = run(a, qs);
  auto t1 = chrono::steady_clock::now();
  print_all(ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
  return 0;
}
