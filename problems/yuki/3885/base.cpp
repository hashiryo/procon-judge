// https://yukicoder.me/problems/no/3885 (General Compositional Power)
//
// 提出は次を実装する。
//   vector<u32> run(int n, u64 m, const vector<u32>& f);
// f(0) = 0、f[1] != 0 の f について、row_i = [x^i] f^{<m>} (i = 0, ..., n-1) と
// col_i = [x^{n-1}] f^{<m+i>} (i = 0, ..., n-1) を、row の n 個、col の n 個の順に 2n 個返す (mod 998244353)。
// ハーネスは、run を 1 回呼ぶ所だけを測る。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n;
  u64 m;
  must_scan(scanf("%d %llu", &n, &m), 2);
  vector<u32> f(n);
  for (u32 &x : f) must_scan(scanf("%u", &x), 1);

  const auto t0 = chrono::steady_clock::now();
  const vector<u32> h = run(n, m, f);
  const auto t1 = chrono::steady_clock::now();

  if (h.size() != size_t(2 * n)) return puts("NG: 係数の数がちがう"), 0;
  for (u32 x : h) printf("%u\n", x);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
