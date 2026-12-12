// https://yukicoder.me/problems/no/1666 (累乗数)
//
// 提出は次を実装する。
//   vector<unsigned long long> run(const vector<unsigned long long>& ks);
//
// T 件 (T <= 500) の K (1 <= K <= 10^9) を受け、K 番目に小さい累乗数 a^b (a >= 1、b >= 2) を
// 順に返す。1 は 1^b として 1 番目に数える。同じ値は 1 回だけ数える。
// 例は 1 から 10 で、1、4、8、9、16、25、27、32、36、49。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int t = fs.next_i32();
  vector<u64> ks(t);
  for (auto &x : ks) x = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const vector<u64> r = run(ks);
  auto t1 = chrono::steady_clock::now();

  print_all(r);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
