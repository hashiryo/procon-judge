// https://hydro.ac/p/spoj-KPRIMES2 (SPOJ KPRIMES2 "Finding the Kth Prime (Hard)")
//
// 提出は次を実装する。
//   std::vector<unsigned> run(const std::vector<unsigned>& ks);
//
// Q 個の問い k (1 <= Q <= 10^5、1 <= k <= 5×10^7) を受け、k 番目の素数を順に返す。
// 篩と Q 回の表引きが計測区間の中に入る。例は k = 1, 10, 100, 1000, 10000, 100000,
// 1000000, 10000000 で 2, 29, 541, 7919, 104729, 1299709, 15485863, 179424673。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int q = fs.next_i32();
  vector<unsigned> ks(q);
  for (auto &k : ks) k = (unsigned)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const vector<unsigned> r = run(ks);
  auto t1 = chrono::steady_clock::now();

  print_all(r);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
