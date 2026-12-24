// 多変数の多項式への合成 (自作、速さの測定用)。
//
// 提出は次を実装する。
//   vector<unsigned> solve(const vector<int>& dim, const vector<unsigned>& f, const vector<unsigned>& g);
// f(g(x_1, ..., x_k)) のうち x_j の次数が dim[j] 未満の項の係数を、g と同じ並びで返す (mod 998244353)。
// ハーネスは、solve を 1 回呼ぶ所だけを測る。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int k, m;
  must_scan(scanf("%d %d", &k, &m), 2);
  vector<int> dim(k);
  size_t N = 1;
  for (int& d : dim) must_scan(scanf("%d", &d), 1), N *= d;
  vector<unsigned> f(m), g(N);
  for (unsigned& x : f) must_scan(scanf("%u", &x), 1);
  for (unsigned& x : g) must_scan(scanf("%u", &x), 1);

  const auto t0 = chrono::steady_clock::now();
  const vector<unsigned> h = solve(dim, f, g);
  const auto t1 = chrono::steady_clock::now();

  if (h.size() != N) return puts("NG: 係数の数がちがう"), 0;
  for (unsigned x : h) printf("%u\n", x);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
