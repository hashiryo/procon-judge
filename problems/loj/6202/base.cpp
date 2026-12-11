// https://loj.ac/p/6202 (「叶氏筛法」)
//
// 提出は次を実装する。
//   unsigned __int128 run(unsigned long long l, unsigned long long r);
//
// l 以上 r 以下の素数の和を返す。1 <= l <= r <= 10^11 で、和は 2^64 を超える
// (r = 10^11 で 2.0×10^20 程度) ので、ハーネスが 128 bit の十進で書く。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

static void put_u128(char *&p, unsigned __int128 v) {
  if (v == 0) {
    *p++ = '0';
    return;
  }
  char tmp[40];
  int n = 0;
  while (v) tmp[n++] = char('0' + (int)(v % 10)), v /= 10;
  while (n) *p++ = tmp[--n];
}

signed main() {
  FastScanner fs;
  const u64 l = (u64)fs.next_int(), r = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const unsigned __int128 ans = run(l, r);
  auto t1 = chrono::steady_clock::now();

  char buf[48], *p = buf;
  put_u128(p, ans);
  *p++ = '\n';
  fwrite(buf, 1, (size_t)(p - buf), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
