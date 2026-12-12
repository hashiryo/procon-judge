// https://hydro.ac/p/luogu-P3383 (洛谷 P3383 「【模板】线性筛素数」)
//
// 提出は次を実装する。
//   std::vector<unsigned> run(unsigned n, const std::vector<unsigned>& ks);
//
// 上限 n と q 個の問い k を受け、小さい方から k 番目の素数を順に返す。篩と q 回の
// 表引きが計測区間の中に入る。n = 10^8、1 <= q <= 10^6 で、k 番目の素数が n を
// 超えないことが保証されている。例は n = 100、k = 1, 2, 3, 4, 5 で 2, 3, 5, 7, 11。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const unsigned n = (unsigned)fs.next_int();
  const int q = fs.next_i32();
  vector<unsigned> ks(q);
  for (auto &k : ks) k = (unsigned)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const vector<unsigned> r = run(n, ks);
  auto t1 = chrono::steady_clock::now();

  print_all(r);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
