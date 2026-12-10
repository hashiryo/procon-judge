// https://hydro.ac/p/spoj-DIVCNT2 (洛谷 SP20173、SPOJ DIVCNT2 "Counting Divisors (square)" の写し)
//
// 提出は次を実装する。
//   vector<unsigned long long> run(const vector<unsigned long long>& ns);
//
// T 個の N を受け、S_2(N) = Σ_{i=1}^{N} d(i²) を順に返す。d は約数の個数で、1 <= N <= 10^12。
// 答えは 64 bit に収まる (N = 10^12 で 2.64×10^14)。
#include "pj.hpp"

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
  const auto r = run(ns);
  auto t1 = chrono::steady_clock::now();

  string out;
  out.reserve((size_t)t * 20);
  char buf[24];
  for (auto v : r) {
    char *p = put_u64(buf, v);
    *p++ = '\n';
    out.append(buf, p);
  }
  fwrite(out.data(), 1, out.size(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
