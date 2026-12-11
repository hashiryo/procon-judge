// https://hydro.ac/p/spoj-SUMPRIM2 (SPOJ SUMPRIM2 "Sum of primes (reverse mode)")
//
// 提出は次を実装する。
//   unsigned long long run(unsigned __int128 s);
//
// 素数の和 S = 2 + 3 + 5 + ... + P を受け、最後に足した素数 P を返す。
// 0 < P <= 10^12 で、S は 2^64 を超える (P = 10^12 で 1.84×10^22 程度) ので、
// ハーネスが 128 bit の十進で読む。pj の FastScanner は 64 bit までしか読めないため、
// ここでは S を文字列として読んで手で畳む。P は 64 bit に収まる。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  const string tok = read_token();
  unsigned __int128 s = 0;
  for (char c : tok) {
    if (c < '0' || c > '9') {
      fprintf(stderr, "input format error\n");
      exit(1);
    }
    s = s * 10 + (unsigned __int128)(c - '0');
  }

  auto t0 = chrono::steady_clock::now();
  const u64 p = run(s);
  auto t1 = chrono::steady_clock::now();

  printf("%llu\n", p);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
