// https://hydro.ac/p/spoj-GCDMAT (洛谷 SP26017、SPOJ GCDMAT "GCD OF MATRIX" の写し)
//
// 提出は次を実装する。
//   vector<unsigned long long> run(unsigned long long n, unsigned long long m,
//                                  const vector<array<unsigned long long, 4>>& qs);
//
// n×m の行列の (i, j) に gcd(i, j) を置き、各問 (i1, j1, i2, j2) の長方形の和を
// 10^9+7 で割った余りを返す。1 <= n, m <= 5×10^4、1 <= T <= 500。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int t = fs.next_i32();
  const u64 n = (u64)fs.next_int();
  const u64 m = (u64)fs.next_int();
  vector<array<u64, 4>> qs(t);
  for (auto &e : qs)
    for (auto &x : e) x = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const auto r = run(n, m, qs);
  auto t1 = chrono::steady_clock::now();

  string out;
  out.reserve((size_t)t * 12);
  char buf[24];
  for (auto v : r) {
    char *p = put_u64(buf, v);
    *p++ = '\n';
    out.append(buf, p);
  }
  fwrite(out.data(), 1, out.size(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
