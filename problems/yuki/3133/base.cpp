// https://yukicoder.me/problems/no/3133 (法B逆元)
//
// 提出は次を実装する。
//   std::optional<unsigned long long> run(unsigned long long n, unsigned long long b);
//
// N (0 <= N <= 10^19) と B (1 <= B <= 10^6) を受け、N i ≡ 1 (mod B) を満たす
// 最小の非負整数 i を返す。そのような i が無ければ std::nullopt を返し、
// ハーネスが NaN と書く。N は 10^19 までなので符号なしの 64 bit で読む。
// 例は (1, 1) で 0、(0, 2) で NaN、(2, 3) で 2。
#include "pj.hpp"
#include "pj_int128.hpp"

#include <optional>

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  const unsigned long long n = (unsigned long long)read_u128();
  const unsigned long long b = (unsigned long long)read_u128();

  auto t0 = chrono::steady_clock::now();
  const auto ans = run(n, b);
  auto t1 = chrono::steady_clock::now();

  if (ans) printf("%llu\n", *ans);
  else fputs("NaN\n", stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
