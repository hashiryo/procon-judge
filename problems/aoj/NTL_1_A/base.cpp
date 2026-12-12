// https://onlinejudge.u-aizu.ac.jp/problems/NTL_1_A (Prime Factorize)
//
// 提出は次を実装する。
//   vector<unsigned long long> run(unsigned long long n);
//
// n (2 <= n <= 10^9) の素因数を、重複を含めて昇順に返す。ハーネスが
// 「n: p1 p2 ...」の形で書く。例は 12 で 12: 2 2 3、126 で 126: 2 3 3 7。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/lib-neo.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const u64 n = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const vector<u64> f = run(n);
  auto t1 = chrono::steady_clock::now();

  string out;
  out.reserve(32 + f.size() * 12);
  char buf[32];
  char *p = put_u64(buf, n);
  out.assign(buf, p);
  out += ':';
  for (u64 q : f) {
    char b[32];
    char *e = put_u64(b, q);
    out += ' ';
    out.append(b, e);
  }
  out += '\n';
  fwrite(out.data(), 1, out.size(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
