// https://hydro.ac/p/luogu-P2257 (洛谷 P2257 "YY的GCD")
//
// 提出は次を実装する。
//   vector<unsigned long long> run(const vector<unsigned long long>& ns,
//                                  const vector<unsigned long long>& ms);
//
// T 件の (N, M) を受け、1 <= x <= N、1 <= y <= M で gcd(x, y) が素数になる組の個数を順に返す。
// 1 <= T <= 10^4、1 <= N, M <= 10^7。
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
  out.reserve((size_t)t * 16);
  char buf[24];
  for (auto v : r) {
    char *p = put_u64(buf, v);
    *p++ = '\n';
    out.append(buf, p);
  }
  fwrite(out.data(), 1, out.size(), stdout);
  report_metrics((long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
}
