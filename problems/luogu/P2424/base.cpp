// https://hydro.ac/p/luogu-P2424 (洛谷 P2424 约数和)
//
// 提出は次を実装する。
//   unsigned long long run(unsigned long long x, unsigned long long y);
//
// X と Y (1 <= X < Y <= 2×10^9) を受け、Σ_{i=X}^{Y} σ(i) を返す。σ は約数の和
// (i 自身を含む)。答えは 2^63 に収まる (Y = 2×10^9 で 3.3×10^18)。
// 入力は 1 行に X と Y。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  u64 x, y;
  must_scan(scanf("%llu %llu", &x, &y), 2);

  auto t0 = chrono::steady_clock::now();
  const u64 ans = run(x, y);
  auto t1 = chrono::steady_clock::now();

  printf("%llu\n", ans);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
