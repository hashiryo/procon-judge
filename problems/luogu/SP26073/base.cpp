// https://hydro.ac/p/spoj-DIVCNT1 (洛谷 SP26073、SPOJ DIVCNT1 "Counting Divisors" の写し)
//
// 提出は次を実装する。
//   vector<unsigned __int128> run(const vector<unsigned long long>& ns);
//
// T 個の N を受け、S_1(N) = Σ_{i≤N} σ_0(i) = Σ_{i≤N} ⌊N/i⌋ を返す。1 ≤ N < 2^63 で、
// 答えは 2^64 を超える (N = 2^63-1 で 4.04×10^20) ので、ハーネスが 128 bit の十進で書く。
// pj の print_all は u128 を 64 bit に切り捨てるため使わず、pj_int128.hpp の put_u128 を使う。
#include "pj.hpp"
#include "pj_int128.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int t = fs.next_i32();
  vector<u64> ns(t);
  for (auto &x : ns) x = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  auto r = run(ns);
  auto t1 = chrono::steady_clock::now();

  string out;
  out.reserve((size_t)t * 21);
  char buf[64];
  for (auto v : r) {
    char *p = put_u128(buf, v);
    *p++ = '\n';
    out.append(buf, p);
  }
  fwrite(out.data(), 1, out.size(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
