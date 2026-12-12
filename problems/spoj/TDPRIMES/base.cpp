// https://hydro.ac/p/spoj-TDPRIMES (SPOJ TDPRIMES "Printing some primes")
//
// 提出は次を実装する。
//   std::vector<unsigned> run(unsigned n);
//
// n 未満の素数を小さい順に並べたときの 1 個目、101 個目、201 個目、… (100 個おき) を
// 順に返す。元の問題は入力が無く n = 10^8 固定なので、本番のケースは n = 10^8 を読む。
// 例は n = 10^8 で 2, 547, 1229, ..., 99995257, 99996931, 99998953。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const unsigned n = (unsigned)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const vector<unsigned> r = run(n);
  auto t1 = chrono::steady_clock::now();

  print_all(r);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
