// https://hydro.ac/p/spoj-DIVCNTK (洛谷 SP34096、SPOJ DIVCNTK "Counting Divisors (general)" の写し)
//
// 提出は次を実装する。
//   vector<unsigned long long> run(const vector<unsigned long long>& ns,
//                                  const vector<unsigned long long>& ks);
//
// T 件の (n, k) を受け、S_k(n) = Σ_{i=1}^{n} d(i^k) mod 2^64 を順に返す。d は約数の個数で、
// 1 <= n, k <= 10^10。答えは 2^64 の余りなので unsigned long long でそのまま出す。
#include "pj.hpp"

#ifndef SUBMISSION_HPP
#define SUBMISSION_HPP "submissions/reference.hpp"
#endif
#include SUBMISSION_HPP

signed main() {
  FastScanner fs;
  const int t = fs.next_i32();
  vector<u64> ns(t), ks(t);
  for (int i = 0; i < t; ++i) ns[i] = (u64)fs.next_int(), ks[i] = (u64)fs.next_int();

  auto t0 = chrono::steady_clock::now();
  const auto r = run(ns, ks);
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
