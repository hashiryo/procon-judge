// https://yukicoder.me/problems/no/3022 (一元一次式 mod 1000000000)
//
// 提出は次を実装する。
//   std::vector<long long> run(const std::vector<std::array<unsigned long long, 2>>& qs);
//
// T (1 <= T <= 10^5) 件の (N, M) (1 <= N, M <= 10^18) を受け、N k + M ≡ 0 (mod 10^9) を
// 満たす最小の正整数 k を順に返す。そのような k が無いときは -1 を返す。
// 例は (1, 1) で 999999999、(2, 1) で -1、(3, 1) で 333333333。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int t = fs.next_i32();
  vector<array<u64, 2>> qs(t);
  for (auto &e : qs)
    for (auto &x : e) x = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const vector<i64> r = run(qs);
  auto t1 = chrono::steady_clock::now();

  print_all(r);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
