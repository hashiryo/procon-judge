// 合成羃 f^{<k>} mod x^n (自作、yukicoder No.3885 の row の出力だけを切り出した問題)。
//
// 提出は次を実装する。
//   vector<u32> run(int n, u64 k, const vector<u32>& f);
// f(0) = 0、f[1] != 0 の f について、f を k 回合成した f^{<k>} mod x^n の係数を n 個返す (mod 998244353)。
// ハーネスは、run を 1 回呼ぶ所だけを測る。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  int n;
  u64 k;
  must_scan(scanf("%d %llu", &n, &k), 2);
  vector<u32> f(n);
  for (u32 &x : f) must_scan(scanf("%u", &x), 1);

  const auto t0 = chrono::steady_clock::now();
  const vector<u32> h = run(n, k, f);
  const auto t1 = chrono::steady_clock::now();

  if (h.size() != size_t(n)) return puts("NG: 係数の数がちがう"), 0;
  for (u32 x : h) printf("%u\n", x);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
