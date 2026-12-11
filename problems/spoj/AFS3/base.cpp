// https://hydro.ac/p/spoj-AFS3 (SPOJ AFS3 "Amazing Factor Sequence (hard)")
//
// 提出は次を実装する。
//   std::vector<unsigned __int128> run(const std::vector<unsigned long long>& ns);
//
// T 個の N (1 <= N < 2^63、T <= 10^5) を受け、S(N) = Σ_{i=1}^{N} s1(i) を順に返す。
// s1(i) は i の真の約数の和で、S(N) = Σ_{i=1}^{N} σ(i) − N(N+1)/2 になる。
// 答えは 2^64 を超える (N = 10^18 で 3.22×10^35) ので、ハーネスが 128 bit の十進で書く。
// pj の print_all は u128 を 64 bit に切り捨てるため、ここでは使わない。
// 入力は 1 行目に T、続く T 行に N。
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
  const int t = fs.next_i32();
  vector<u64> ns(t);
  for (auto &x : ns) x = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const auto r = run(ns);
  auto t1 = chrono::steady_clock::now();

  string out;
  out.reserve((size_t)t * 21);
  char buf[64];
  for (auto v : r) {
    char *p = buf;
    put_u128(p, v);
    *p++ = '\n';
    out.append(buf, p);
  }
  fwrite(out.data(), 1, out.size(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
