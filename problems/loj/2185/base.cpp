// https://loj.ac/p/2185 (「SDOI2015」约数个数和)
//
// 提出は次を実装する。
//   vector<unsigned long long> run(const vector<unsigned long long>& ns,
//                                  const vector<unsigned long long>& ms);
//
// T 件の (N, M) を受け、Σ_{i=1}^{N} Σ_{j=1}^{M} d(i·j) を順に返す。d は約数の個数。
// 1 <= N, M <= 5*10^4、1 <= T <= 5*10^4。答えは 64 bit に収まる (最大で 10^18 より小さい)。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int t = fs.next_i32();
  vector<u64> ns(t), ms(t);
  for (int i = 0; i < t; ++i) ns[i] = (u64)fs.next_int(), ms[i] = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const auto r = run(ns, ms);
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
