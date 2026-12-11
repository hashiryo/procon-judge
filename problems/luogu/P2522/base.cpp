// https://hydro.ac/p/luogu-P2522 (洛谷 P2522 "[HAOI2011] Problem b")
//
// 提出は次を実装する。
//   vector<unsigned long long> run(const vector<array<unsigned long long, 5>>& qs);
//
// 各問 (a, b, c, d, k) に対し、a <= x <= b、c <= y <= d、gcd(x, y) = k となる組の個数を返す。
// 1 <= n, k <= 5×10^4、1 <= a <= b <= 5×10^4、1 <= c <= d <= 5×10^4。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int t = fs.next_i32();
  vector<array<u64, 5>> qs(t);
  for (auto &e : qs)
    for (auto &x : e) x = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const auto r = run(qs);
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
